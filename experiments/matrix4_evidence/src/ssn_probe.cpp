// SPDX-License-Identifier: Apache-2.0
//
// EXPERIMENTAL EVIDENCE HARNESS (not production code, no Matrix4 implementation).
//
// Purpose: observe, on the compiler and CPU that build and run this file,
// whether the values that four conceptual consumers of a stored matrix N
// (norm, residual, final rescale, finiteness check) actually read are one
// stored bit pattern per element, for several storage strategies. It also
// compares each consumer's output with a software model of the stated
// flush premise. It proves nothing about other compilers, flags or CPUs.
//
// N is produced from test inputs by an expression with a multiply-add and a
// division, standing in for "adjugate numerator / determinant". The inputs
// are chosen so that fused and unfused evaluation of the numerator differ.

#include <algorithm>
#include <array>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

#include "common.hpp"
#include "ctx.hpp"

#if ME_X64
#include <immintrin.h>
#endif

namespace {

using me::bits;

struct Inputs {
    float a[16], b[16], c[16], e[16];  // numerator terms: a*b + c*e
    float d;                           // divisor
    float B[16];                       // stand-in for the scaled matrix B
    int ilog;                          // stand-in for the exponent e of the draft
};

// --- reference evaluations of one element of N (explicit, not compiler-chosen) ---
#if ME_X64
ME_NOINLINE float eval_plain(const Inputs& in, int i) {  // two products, one add, one division
    const __m128 p = _mm_mul_ss(_mm_set_ss(in.a[i]), _mm_set_ss(in.b[i]));
    const __m128 q = _mm_mul_ss(_mm_set_ss(in.c[i]), _mm_set_ss(in.e[i]));
    return _mm_cvtss_f32(_mm_div_ss(_mm_add_ss(p, q), _mm_set_ss(in.d)));
}
#else
ME_NOINLINE float eval_plain(const Inputs& in, int i) {
    volatile float p = in.a[i] * in.b[i];
    volatile float q = in.c[i] * in.e[i];
    return (p + q) / in.d;
}
#endif
ME_NOINLINE float eval_fused1(const Inputs& in, int i) {  // fma(a, b, c*e) / d
    return std::fma(in.a[i], in.b[i], in.c[i] * in.e[i]) / in.d;
}
ME_NOINLINE float eval_fused2(const Inputs& in, int i) {  // fma(c, e, a*b) / d
    return std::fma(in.c[i], in.e[i], in.a[i] * in.b[i]) / in.d;
}

// --- storage strategies. All expose view(), whose operator[] is one *use* of N(i). ---

// S-expr: no storage. Every use evaluates the source expression again.
struct SrcExpr {
    static constexpr const char* kName = "expr";
    const Inputs& in;
    explicit SrcExpr(const Inputs& i) : in(i) {}
    struct View {
        const Inputs& in;
        float operator[](int i) const { return (in.a[i] * in.b[i] + in.c[i] * in.e[i]) / in.d; }
    };
    View view() const { return View{in}; }
};

// S-array: N written once to a local array by inlinable code; consumers read the array.
struct SrcArray {
    static constexpr const char* kName = "array";
    std::array<float, 16> n{};
    explicit SrcArray(const Inputs& in) {
        for (int i = 0; i < 16; ++i)
            n[i] = (in.a[i] * in.b[i] + in.c[i] * in.e[i]) / in.d;
    }
    struct View {
        const float* p;
        float operator[](int i) const { return p[i]; }
    };
    View view() const { return View{n.data()}; }
};

// S-copy: as S-array, but every consumer first copies the array to its own local copy.
struct SrcCopy {
    static constexpr const char* kName = "copy";
    std::array<float, 16> n{};
    explicit SrcCopy(const Inputs& in) {
        for (int i = 0; i < 16; ++i)
            n[i] = (in.a[i] * in.b[i] + in.c[i] * in.e[i]) / in.d;
    }
    struct View {
        std::array<float, 16> local;
        float operator[](int i) const { return local[i]; }
    };
    View view() const { return View{n}; }
};

// S-volatile: N stored in volatile-qualified objects; every use is a volatile read.
struct SrcVolatile {
    static constexpr const char* kName = "volatile";
    volatile float n[16];
    explicit SrcVolatile(const Inputs& in) {
        for (int i = 0; i < 16; ++i)
            n[i] = (in.a[i] * in.b[i] + in.c[i] * in.e[i]) / in.d;
    }
    struct View {
        const volatile float* p;
        float operator[](int i) const { return p[i]; }
    };
    View view() const { return View{n}; }
};

// S-opaque: N produced by a non-inlined function into an ordinary array.
ME_NOINLINE void produce_opaque(const Inputs& in, float* out) {
    for (int i = 0; i < 16; ++i)
        out[i] = (in.a[i] * in.b[i] + in.c[i] * in.e[i]) / in.d;
}
struct SrcOpaque {
    static constexpr const char* kName = "opaque";
    std::array<float, 16> n{};
    explicit SrcOpaque(const Inputs& in) { produce_opaque(in, n.data()); }
    struct View {
        const float* p;
        float operator[](int i) const { return p[i]; }
    };
    View view() const { return View{n.data()}; }
};

// --- the four conceptual consumers; each records the bit pattern of every N value it reads ---
struct Witness {
    std::uint32_t norm[16];
    std::uint32_t res[64];  // indexed ((i*4+j)*4+k): the read of N(k,j) in row i's residual
    std::uint32_t scale[16];
    std::uint32_t fin[16];
};
struct Out {
    float norm;
    float rho;
    float scaled[16];
    int finite_count;
    Witness w;
};

template <class Src>
ME_NOINLINE void run(const Inputs& in, Out& out) {
    Src src(in);
    {  // consumer 1: infinity norm of N (row sums left to right, maximum by sequential comparison)
        auto n = src.view();
        float best = 0.0f;
        for (int i = 0; i < 4; ++i) {
            float s = 0.0f;
            for (int j = 0; j < 4; ++j) {
                const float x = n[i * 4 + j];
                out.w.norm[i * 4 + j] = bits(x);
                const float ax = std::fabs(x);
                s = (j == 0) ? ax : s + ax;
            }
            if (s > best)
                best = s;
        }
        out.norm = best;
    }
    {  // consumer 2: residual B*N - I, then its infinity norm
        auto n = src.view();
        float best = 0.0f;
        for (int i = 0; i < 4; ++i) {
            float rowsum = 0.0f;
            for (int j = 0; j < 4; ++j) {
                float acc = 0.0f;
                for (int k = 0; k < 4; ++k) {
                    const float x = n[k * 4 + j];
                    out.w.res[(i * 4 + j) * 4 + k] = bits(x);
                    const float p = in.B[i * 4 + k] * x;
                    acc = (k == 0) ? p : acc + p;
                }
                const float r = acc - (i == j ? 1.0f : 0.0f);
                const float ar = std::fabs(r);
                rowsum = (j == 0) ? ar : rowsum + ar;
            }
            if (rowsum > best)
                best = rowsum;
        }
        out.rho = best;
    }
    {  // consumer 3: final rescale scalbn(N, -e)
        auto n = src.view();
        for (int i = 0; i < 16; ++i) {
            const float x = n[i];
            out.w.scale[i] = bits(x);
            out.scaled[i] = std::scalbn(x, -in.ilog);
        }
    }
    {  // consumer 4: finiteness check
        auto n = src.view();
        int cnt = 0;
        for (int i = 0; i < 16; ++i) {
            const float x = n[i];
            out.w.fin[i] = bits(x);
            if (std::isfinite(x))
                ++cnt;
        }
        out.finite_count = cnt;
    }
}

// --- software model of the stated flush premise, evaluated in the default environment ---
float flush(float x) {
    return (x != 0.0f && std::fabs(x) < FLT_MIN) ? 0.0f : x;
}

float predict_norm(const Witness& w, bool ftz, bool daz) {
    float best = 0.0f;
    for (int i = 0; i < 4; ++i) {
        float s = 0.0f;
        for (int j = 0; j < 4; ++j) {
            float x = me::from_bits(w.norm[i * 4 + j]);
            if (daz)
                x = flush(x);
            const float ax = std::fabs(x);
            if (j == 0) {
                s = ax;
            } else {
                const float sd = daz ? flush(s) : s;
                s = sd + ax;
                if (ftz)
                    s = flush(s);
            }
        }
        if ((daz ? flush(s) : s) > best)
            best = s;
    }
    return best;
}

float predict_rho(const Inputs& in, const Witness& w, bool ftz, bool daz) {
    float best = 0.0f;
    for (int i = 0; i < 4; ++i) {
        float rowsum = 0.0f;
        for (int j = 0; j < 4; ++j) {
            float acc = 0.0f;
            for (int k = 0; k < 4; ++k) {
                float x = me::from_bits(w.res[(i * 4 + j) * 4 + k]);
                float b = in.B[i * 4 + k];
                if (daz) {
                    x = flush(x);
                    b = flush(b);
                }
                float p = b * x;
                if (ftz)
                    p = flush(p);
                if (k == 0) {
                    acc = p;
                } else {
                    acc = (daz ? flush(acc) : acc) + p;
                    if (ftz)
                        acc = flush(acc);
                }
            }
            float r = (daz ? flush(acc) : acc) - (i == j ? 1.0f : 0.0f);
            if (ftz)
                r = flush(r);
            const float ar = std::fabs(r);
            if (j == 0) {
                rowsum = ar;
            } else {
                rowsum = (daz ? flush(rowsum) : rowsum) + (daz ? flush(ar) : ar);
                if (ftz)
                    rowsum = flush(rowsum);
            }
        }
        if ((daz ? flush(rowsum) : rowsum) > best)
            best = rowsum;
    }
    return best;
}

// --- test-input generation (std::mt19937 is specified exactly; no STL distributions) ---
struct Gen {
    std::mt19937 rng;
    explicit Gen(unsigned seed) : rng(seed) {}
    double u01() { return static_cast<double>(rng() >> 8) / 16777216.0; }
    double sgn() { return (rng() & 1u) ? 1.0 : -1.0; }
};

Inputs make_inputs(Gen& g, bool subnormal_case) {
    Inputs in{};
    for (int i = 0; i < 16; ++i) {
        const int sa = subnormal_case ? -64 + static_cast<int>(g.rng() % 6u) - 2 : 0;
        const int sb = subnormal_case ? -64 + static_cast<int>(g.rng() % 6u) - 2 : 0;
        const double a = g.sgn() * (0.5 + 1.5 * g.u01()) * std::ldexp(1.0, sa);
        const double b = g.sgn() * (0.5 + 1.5 * g.u01()) * std::ldexp(1.0, sb);
        const double c = g.sgn() * (0.5 + 1.5 * g.u01()) * std::ldexp(1.0, subnormal_case ? -64 : 0);
        const float af = static_cast<float>(a), bf = static_cast<float>(b), cf = static_cast<float>(c);
        // choose e so that a*b + c*e nearly cancels: fused and unfused results then differ
        const double e0 = -(static_cast<double>(af) * bf) / cf;
        const int k = static_cast<int>(g.rng() % 5u) - 2;
        in.a[i] = af;
        in.b[i] = bf;
        in.c[i] = cf;
        in.e[i] = static_cast<float>(e0 * (1.0 + k * std::ldexp(1.0, -23)));
    }
    in.d = static_cast<float>(0.5 + 1.5 * g.u01());
    for (int i = 0; i < 16; ++i)
        in.B[i] = static_cast<float>(g.sgn() * (0.05 + 1.95 * g.u01()));
    in.B[0] = 1.25f;
    in.ilog = static_cast<int>(g.rng() % 13u) - 6;
    return in;
}

struct Mode {
    const char* name;
    unsigned mxcsr;  // FTZ/DAZ bits (round to nearest)
    bool ftz, daz;
};

#if ME_X64
using Scope = me::MxcsrGuard;
const Mode kModes[] = {{"gradual", 0, false, false},
                       {"ftz", me::kFtz, true, false},
                       {"daz", me::kDaz, false, true},
                       {"ftz+daz", me::kFtz | me::kDaz, true, true}};
#else
struct Scope {
    explicit Scope(unsigned) {}
};
const Mode kModes[] = {{"gradual", 0, false, false}};
#endif

template <class Src>
void exercise(const std::vector<Inputs>& v, const Mode& m, const char* case_name) {
    int witness_bad = 0, norm_ok = 0, rho_ok = 0, sprime_ok = 0, finite_ok = 0;
    long eq_plain = 0, eq_f1 = 0, eq_f2 = 0, total_elems = 0;
    for (const Inputs& in : v) {
        Out o{};
        float refP[16], refF1[16], refF2[16];
        {
            Scope scope(m.mxcsr);
            run<Src>(in, o);
            for (int i = 0; i < 16; ++i) {
                refP[i] = eval_plain(in, i);
                refF1[i] = eval_fused1(in, i);
                refF2[i] = eval_fused2(in, i);
            }
        }
        // 1. do all consumers read the same bit pattern for every element?
        bool bad = false;
        for (int i = 0; i < 16; ++i) {
            const std::uint32_t ref = o.w.norm[i];
            if (o.w.scale[i] != ref || o.w.fin[i] != ref)
                bad = true;
            const int k = i / 4, j = i % 4;
            for (int r = 0; r < 4; ++r)
                if (o.w.res[(r * 4 + j) * 4 + k] != ref)
                    bad = true;
            total_elems += 1;
            eq_plain += (ref == bits(refP[i]));
            eq_f1 += (ref == bits(refF1[i]));
            eq_f2 += (ref == bits(refF2[i]));
        }
        witness_bad += bad;
        // 2. do consumer outputs agree with the software flush model applied to the witnessed values?
        norm_ok += (bits(o.norm) == bits(predict_norm(o.w, m.ftz, m.daz)));
        rho_ok += (bits(o.rho) == bits(predict_rho(in, o.w, m.ftz, m.daz)));
        // 3. premise S' for scalbn on the witnessed values (exact for normal in/out, else error <= lambda*max(1,2^n))
        bool sp = true;
        for (int i = 0; i < 16; ++i) {
            const double x = static_cast<double>(me::from_bits(o.w.scale[i]));
            const double exact = std::ldexp(x, -in.ilog);
            const double got = static_cast<double>(o.scaled[i]);
            const bool normal_in = (x == 0.0) || (std::fabs(x) >= static_cast<double>(FLT_MIN));
            const bool normal_out = (exact == 0.0) || (std::fabs(exact) >= static_cast<double>(FLT_MIN));
            if (normal_in && normal_out) {
                if (got != exact)
                    sp = false;
            } else if (std::fabs(got - exact) >
                       static_cast<double>(FLT_MIN) * std::max(1.0, std::ldexp(1.0, -in.ilog))) {
                sp = false;
            }
        }
        sprime_ok += sp;
        finite_ok += (o.finite_count == 16);
    }
    const int t = static_cast<int>(v.size());
    std::printf(
        "RESULT mode=%-8s case=%-9s strategy=%-8s trials=%d witness_mismatch_trials=%d "
        "norm_matches_model=%d rho_matches_model=%d scalbn_Sprime_ok=%d finite_all=%d\n",
        m.name, case_name, Src::kName, t, witness_bad, norm_ok, rho_ok, sprime_ok, finite_ok);
    std::printf(
        "NCLASS mode=%-8s case=%-9s strategy=%-8s elements=%ld equal_plain=%ld equal_fused(a*b,+c*e)=%ld "
        "equal_fused(c*e,+a*b)=%ld\n",
        m.name, case_name, Src::kName, total_elems, eq_plain, eq_f1, eq_f2);
}

// Negative control: consumers deliberately use two different evaluations of N.
void negative_control(const std::vector<Inputs>& v) {
    int differs = 0, rho_changes = 0;
    for (const Inputs& in : v) {
        int d = 0;
        float np[16], nf[16];
        for (int i = 0; i < 16; ++i) {
            np[i] = eval_plain(in, i);
            nf[i] = eval_fused1(in, i);
            d += (bits(np[i]) != bits(nf[i]));
        }
        differs += (d != 0);
        auto rho = [&](const float* n) {
            float best = 0.0f;
            for (int i = 0; i < 4; ++i) {
                float rs = 0.0f;
                for (int j = 0; j < 4; ++j) {
                    float acc = 0.0f;
                    for (int k = 0; k < 4; ++k) {
                        const float p = in.B[i * 4 + k] * n[k * 4 + j];
                        acc = (k == 0) ? p : acc + p;
                    }
                    const float ar = std::fabs(acc - (i == j ? 1.0f : 0.0f));
                    rs = (j == 0) ? ar : rs + ar;
                }
                best = std::max(best, rs);
            }
            return best;
        };
        rho_changes += (bits(rho(np)) != bits(rho(nf)));
    }
    std::printf(
        "NEGCTRL trials=%zu trials_where_plain_and_fused_N_differ=%d trials_where_residual_norm_bits_differ=%d\n",
        v.size(), differs, rho_changes);
}

// Same source expression, two translation-unit contexts (see ctx.hpp): do the bits agree?
void context_test(const std::vector<Inputs>& v) {
    long elems = 0, differ = 0, a_eq_plain = 0, b_eq_plain = 0;
    for (const Inputs& in : v) {
        for (int i = 0; i < 16; ++i) {
            const float x = ctx_a_expr(in.a[i], in.b[i], in.c[i], in.e[i], in.d);
            const float y = ctx_b_expr(in.a[i], in.b[i], in.c[i], in.e[i], in.d);
            const float p = eval_plain(in, i);
            ++elems;
            differ += (bits(x) != bits(y));
            a_eq_plain += (bits(x) == bits(p));
            b_eq_plain += (bits(y) == bits(p));
        }
    }
    std::printf(
        "CTXTEST elements=%ld ctx_a_vs_ctx_b_bits_differ=%ld ctx_a_equals_unfused_intrinsics=%ld "
        "ctx_b_equals_unfused_intrinsics=%ld\n",
        elems, differ, a_eq_plain, b_eq_plain);
}

template <class Src>
void exercise_all(const std::vector<Inputs>& v, const Mode& m, const char* c) {
    exercise<Src>(v, m, c);
}

}  // namespace

int main(int argc, char** argv) {
    int trials = 2000;
    unsigned seed = 12345u;
    for (int i = 1; i + 1 < argc; i += 2) {
        if (std::string(argv[i]) == "--trials")
            trials = std::atoi(argv[i + 1]);
        if (std::string(argv[i]) == "--seed")
            seed = static_cast<unsigned>(std::atoi(argv[i + 1]));
    }
    me::print_banner("ssn_probe");
    std::printf("BANNER trials=%d seed=%u\n", trials, seed);

    Gen g(seed);
    std::vector<Inputs> normal_set, sub_set;
    for (int i = 0; i < trials; ++i)
        normal_set.push_back(make_inputs(g, false));
    for (int i = 0; i < trials; ++i)
        sub_set.push_back(make_inputs(g, true));

    negative_control(normal_set);
    context_test(normal_set);
    for (const Mode& m : kModes) {
        exercise_all<SrcExpr>(normal_set, m, "normal");
        exercise_all<SrcArray>(normal_set, m, "normal");
        exercise_all<SrcCopy>(normal_set, m, "normal");
        exercise_all<SrcVolatile>(normal_set, m, "normal");
        exercise_all<SrcOpaque>(normal_set, m, "normal");
        exercise_all<SrcExpr>(sub_set, m, "subnormal");
        exercise_all<SrcArray>(sub_set, m, "subnormal");
        exercise_all<SrcCopy>(sub_set, m, "subnormal");
        exercise_all<SrcVolatile>(sub_set, m, "subnormal");
        exercise_all<SrcOpaque>(sub_set, m, "subnormal");
    }
    std::printf("DONE ssn_probe\n");
    return 0;
}
