// SPDX-License-Identifier: Apache-2.0
//
// EXPERIMENTAL, NON-NORMATIVE EVIDENCE HARNESS (not production code).
// Test driver for checklists B1-B6 and the behavioural part of B8 of
// docs/analysis/matrix4/V30_FINAL_BLOCKER_RESOLUTION.md section 4. It evaluates only the residual
// certificate over caller-supplied B and N. The double-precision Gauss-Jordan routine below is a
// TEST-ONLY source of candidate N values; it is not part of the certificate and is not an
// inverse algorithm of the library. Exact checks use the repository's exact oracle
// (tests/support, read-only reuse).
//
// No fast-math option is used anywhere. FP environment (FTZ/DAZ) is changed only through MXCSR
// (x86-64); on other targets only the gradual-underflow mode runs and the rest is reported
// as not run.

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include <arnsf_test/exact.hpp>

#include "cert.hpp"
#include "cert_probe.hpp"
#include "cert_run.hpp"
#include "standin.hpp"

#if defined(_M_X64) || defined(__x86_64__)
#define ME_X64 1
#include <xmmintrin.h>
#else
#define ME_X64 0
#endif

#ifndef ME_CONFIG_NAME
#define ME_CONFIG_NAME "unnamed"
#endif
#ifndef ME_FLAGS_STR
#define ME_FLAGS_STR "unrecorded"
#endif

using arnsf_test::exact;
using Q = arnsf_test::Rational;
using cert::Status;

namespace {

// ---------------------------------------------------------------- FP environment
struct Mode {
    const char* name;
    bool ftz, daz;
};
const Mode kModes[] = {{"gradual", false, false}, {"FTZ", true, false}, {"DAZ", false, true}, {"FTZ+DAZ", true, true}};

#if ME_X64
class ModeGuard {
public:
    explicit ModeGuard(const Mode& m) : saved_(_mm_getcsr()) {
        unsigned v = saved_ & ~(0x8000u | 0x0040u | 0x6000u);  // clear FTZ, DAZ, rounding control (nearest)
        if (m.ftz)
            v |= 0x8000u;
        if (m.daz)
            v |= 0x0040u;
        _mm_setcsr(v);
    }
    ~ModeGuard() { _mm_setcsr(saved_); }
    ModeGuard(const ModeGuard&) = delete;
    ModeGuard& operator=(const ModeGuard&) = delete;

private:
    unsigned saved_;
};
#else
struct ModeGuard {
    explicit ModeGuard(const Mode&) {}
};
#endif
bool mode_available(const Mode& m) {
    return ME_X64 || (!m.ftz && !m.daz);
}

// ---------------------------------------------------------------- accounting
struct Cell {
    long run = 0, fail = 0;
    std::string first;
};
std::map<std::string, Cell> g_cells;
std::map<std::string, std::string> g_info;  // free-form observation lines (kept sorted)
long g_total_fail = 0;
std::map<std::string, long>
    g_variant_diff;  // per section.type: evaluations where volatile and plain variants differ in rho_hat or status

void check(const std::string& key, bool ok, const std::string& detail = std::string()) {
    Cell& c = g_cells[key];
    ++c.run;
    if (!ok) {
        ++c.fail;
        ++g_total_fail;
        if (c.fail <= 3)
            std::printf("FAIL %s: %s\n", key.c_str(), detail.c_str());
        if (c.first.empty())
            c.first = detail;
    }
}
void info(const std::string& key, const std::string& text) {
    g_info[key] = text;
}

// ---------------------------------------------------------------- rng and generators
struct Rng {
    std::uint64_t s;
    std::uint64_t next() {  // splitmix64
        std::uint64_t z = (s += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
    double u01() { return static_cast<double>(next() >> 11) * (1.0 / 9007199254740992.0); }
    int range(int lo, int hi) { return lo + static_cast<int>(next() % static_cast<std::uint64_t>(hi - lo + 1)); }
    bool coin(double p) { return u01() < p; }
};

template <class T>
T mag(Rng& r, int klo, int khi, bool neg = true) {  // +-(1+f)*2^k
    const double f = 1.0 + r.u01();
    const int k = r.range(klo, khi);
    const T v = static_cast<T>(std::ldexp(f, k));
    return (neg && r.coin(0.5)) ? -v : v;
}

bool inv_d(const double* A, double* X) {  // Gauss-Jordan with partial pivoting (test-only)
    double a[4][8];
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) {
            a[i][j] = A[4 * i + j];
            a[i][4 + j] = (i == j) ? 1.0 : 0.0;
        }
    for (int c = 0; c < 4; ++c) {
        int p = c;
        for (int r = c + 1; r < 4; ++r)
            if (std::fabs(a[r][c]) > std::fabs(a[p][c]))
                p = r;
        if (a[p][c] == 0.0 || !std::isfinite(a[p][c]))
            return false;
        if (p != c)
            for (int j = 0; j < 8; ++j)
                std::swap(a[p][j], a[c][j]);
        const double d = a[c][c];
        for (int j = 0; j < 8; ++j)
            a[c][j] /= d;
        for (int r = 0; r < 4; ++r) {
            if (r == c)
                continue;
            const double f = a[r][c];
            if (f == 0.0)
                continue;
            for (int j = 0; j < 8; ++j)
                a[r][j] -= f * a[c][j];
        }
    }
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            X[4 * i + j] = a[i][4 + j];
    for (int i = 0; i < 16; ++i)
        if (!std::isfinite(X[i]))
            return false;
    return true;
}

template <class T>
bool cand_N(const T* B, T* N, double scale = 1.0) {  // N = round(scale * inv(B))
    double Bd[16], X[16];
    for (int i = 0; i < 16; ++i)
        Bd[i] = static_cast<double>(B[i]);
    if (!inv_d(Bd, X))
        return false;
    for (int i = 0; i < 16; ++i)
        N[i] = static_cast<T>(X[i] * scale);
    return true;
}

template <class T>
constexpr int EMIN() {
    return cert::Traits<T>::emin;
}
template <class T>
constexpr int PREC() {
    return cert::Traits<T>::p;
}

// diagonally dominant, max element in [1,2): diagonal in [1,2), off-diagonal 2^k with k in [klo,khi]
template <class T>
void gen_wellcond(Rng& r, T* B, int klo, int khi) {
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            B[4 * i + j] = (i == j) ? mag<T>(r, 0, 0) : mag<T>(r, klo, khi);
}
// harder conditioning: a near-singular 2x2 block [[a, a],[a, a(1+2^-j)]] (kappa about 2^(j+2)) plus
// tiny off-block elements; max element stays in [1,2)
template <class T>
void gen_nearsingular(Rng& r, T* B, int j, int klo, int khi) {
    for (int i = 0; i < 16; ++i)
        B[i] = 0;
    const T a = mag<T>(r, 0, 0, false) * T(0.75);  // in [0.75, 1.5)
    B[0] = a;
    B[1] = a;
    B[4] = a;
    B[5] = a * (T(1) + std::ldexp(T(1), -j));
    B[10] = mag<T>(r, 0, 0);
    B[15] = mag<T>(r, 0, 0);
    for (int i = 0; i < 4; ++i)
        for (int c = 0; c < 4; ++c)
            if (B[4 * i + c] == 0 && r.coin(0.5))
                B[4 * i + c] = mag<T>(r, klo, khi);
}
// subnormal-heavy: off-diagonals subnormal with probability .6
template <class T>
void gen_subnormal(Rng& r, T* B) {
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) {
            if (i == j) {
                B[4 * i + j] = mag<T>(r, 0, 0);
                continue;
            }
            const double u = r.u01();
            if (u < 0.6)
                B[4 * i + j] = mag<T>(r, EMIN<T>() - PREC<T>() + 1, EMIN<T>() - 1);  // subnormal
            else if (u < 0.8)
                B[4 * i + j] = mag<T>(r, EMIN<T>(), EMIN<T>() + 10);  // just normal
            else
                B[4 * i + j] = T(0);
        }
}

// ---------------------------------------------------------------- exact oracle helpers
Q qabs(const Q& a) {
    return a.abs();
}
Q qpow2(int k) {
    return Q(1).timesPow2(k);
}
Q qdec(long long num, long long den) {
    return Q(num) / Q(den);
}

template <class T>
Q qnorm(const T* X) {
    Q best;
    for (int r = 0; r < 4; ++r) {
        Q s;
        for (int c = 0; c < 4; ++c)
            s = s + qabs(exact(X[4 * r + c]));
        if (r == 0 || s > best)
            best = s;
    }
    return best;
}
template <class T, class U>
Q qresid(const T* B, const U* N) {  // ||B*N - I||inf, exact
    Q best;
    for (int i = 0; i < 4; ++i) {
        Q row;
        for (int j = 0; j < 4; ++j) {
            Q acc;
            for (int k = 0; k < 4; ++k)
                acc = acc + exact(B[4 * i + k]) * exact(N[4 * k + j]);
            if (i == j)
                acc = acc - Q(1);
            row = row + qabs(acc);
        }
        if (i == 0 || row > best)
            best = row;
    }
    return best;
}
double qtod(const Q& q) {  // for reporting only; denominators here are powers of two
    if (q.isZero())
        return 0.0;
    const int nb = q.num().bitLength();
    const int sh = nb > 60 ? nb - 60 : 0;
    const double top = std::strtod(q.num().abs().shiftedRight(sh).toString().c_str(), nullptr);
    const int dk = q.den().bitLength() - 1;
    return (q.sign() < 0 ? -1.0 : 1.0) * std::ldexp(top, sh - dk);
}

template <class T>
T flush_daz(T x) {
    return (x != T(0) && std::fabs(x) < std::numeric_limits<T>::min()) ? T(0) : x;
}

template <class T>
struct Bnd {
    Q u = qpow2(-PREC<T>()), lam = qpow2(EMIN<T>()), eta = qpow2(EMIN<T>() - PREC<T>());
    Q gam(int n) const {
        const Q nu = Q(n) * u;
        return nu / (Q(1) - nu);
    }
    // rho_M (M2, rounded up) for the exact residual when the tests pass: 0.6562505 float, 0.6562501 double
    Q rhoM() const { return sizeof(T) == 4 ? qdec(6562505, 10000000) : qdec(6562501, 10000000); }
};

struct Agg {  // maxima over a run, for reporting
    double maxRho = 0, maxRhoAcc = 0, maxMR = 0;
    long accepts = 0, evals = 0;
};

// Verifies every inequality of the draft that the evaluated data allow; `key` is a prefix.
// B,N are the stored data; m (nullable) is the original matrix, e the exponent used.
template <class T>
void verify(const std::string& key, const Mode& mode, const T* B, const T* N, const T* m, int e, const cert::Out<T>& o,
            Agg& agg) {
    const Bnd<T> bd;
    const bool flush = mode.ftz || mode.daz;
    ++agg.evals;
    if (o.normsReached) {
        const Q g3 = bd.gam(3), nuE = qnorm(N), beE = qnorm(B);
        if (std::isfinite(o.nu) && std::isfinite(o.beta)) {
            const Q nuH = exact(o.nu), beH = exact(o.beta);
            check(key + ".norm_N", (Q(1) - g3) * nuE - Q(5) * bd.lam < nuH && nuH <= (Q(1) + g3) * nuE,
                  "norm of N outside lemma interval");
            check(key + ".norm_B", (Q(1) - g3) * beE - Q(5) * bd.lam < beH && beH <= (Q(1) + g3) * beE,
                  "norm of B outside lemma interval");
            if (std::isfinite(o.kappa)) {
                const Q kH = exact(o.kappa), kE = beE * nuE;
                const Q rhs = ((kH + bd.lam) / (Q(1) - bd.u) + Q(5) * bd.lam * beH + Q(4) * bd.lam * nuH +
                               Q(20) * bd.lam * bd.lam) /
                              ((Q(1) - g3) * (Q(1) - g3));
                check(key + ".kappa_bound", kE < rhs, "exact kappa not below the draft bound (section 4.5)");
            }
        }
    }
    if (o.residualReached) {
        const Q g3 = bd.gam(3), g4 = bd.gam(4), g5 = bd.gam(5);
        const Q rH = qnorm(o.Rhat);
        const Q rhoH = exact(o.rho);
        check(key + ".norm_R", (Q(1) - g3) * rH - Q(5) * bd.lam < rhoH && rhoH <= (Q(1) + g3) * rH,
              "norm of R_hat outside lemma interval");
        // exact residual of the stored data (and of B' = DAZ(B) under DAZ)
        T Bp[16];
        for (int i = 0; i < 16; ++i)
            Bp[i] = mode.daz ? flush_daz(B[i]) : B[i];
        const Q rho = qresid(B, N), rhoP = qresid(Bp, N);
        const Q kE = qnorm(B) * qnorm(N);
        const Q eta4 = Q(16) * (Q(1) + bd.u) * (Q(1) + bd.u) * (Q(1) + bd.u) * (Q(1) + bd.u) * bd.eta;
        Q allow;  // flush allowance of the draft (conservative bound, section 4.5)
        if (flush)
            allow = Q(96) * bd.lam + Q(4) * bd.lam * qnorm(N);
        const Q rhs = rH + g5 * kE + g4 + eta4 + allow;
        check(key + ".rho_vs_Rhat", rho <= rhs,
              "exact residual above ||R_hat|| + gamma5*kappa + gamma4 + underflow terms (M2)");
        check(key + ".rhoPrime_vs_Rhat", rhoP <= rhs, "same for B' = DAZ(B)");
        agg.maxRho = std::max(agg.maxRho, qtod(rhoP));
        if (o.status == Status::Accept) {
            ++agg.accepts;
            agg.maxRhoAcc = std::max(agg.maxRhoAcc, qtod(rhoP));
            check(key + ".accept_rho_lt_rhoM", rhoP < bd.rhoM() + allow && rho < bd.rhoM() + allow,
                  "accepted but exact residual not below rho_M (+allowance)");
            check(key + ".accept_rho_lt_1", rho < Q(1) && rhoP < Q(1), "accepted but exact residual >= 1");
            check(key + ".accept_rhohat_le_half", o.rho <= T(0.5), "accepted with rho_hat > 1/2");
            if (m != nullptr && e >= cert::Traits<T>::e_lo && e <= cert::Traits<T>::e_hi) {
                Q best;  // ||m*R - I||inf with the returned R
                for (int i = 0; i < 4; ++i) {
                    Q row;
                    for (int j = 0; j < 4; ++j) {
                        Q acc;
                        for (int k = 0; k < 4; ++k)
                            acc = acc + exact(m[4 * i + k]) * exact(o.R[4 * k + j]);
                        if (i == j)
                            acc = acc - Q(1);
                        row = row + qabs(acc);
                    }
                    if (i == 0 || row > best)
                        best = row;
                }
                agg.maxMR = std::max(agg.maxMR, qtod(best));
                check(key + ".accept_mR_lt_bound", best < (flush ? qdec(907, 1000) : qdec(66, 100)),
                      "accepted in range but ||m*R - I|| not below 0.66 (gradual) / 0.907 (flush)");
                check(key + ".accept_mR_lt_1", best < Q(1), "accepted in range but ||m*R - I|| >= 1");
            }
        }
    }
}

// Runs both storage variants (S2 volatile and plain) on the same caller-supplied B and N, verifies
// BOTH against the exact oracle, and returns the volatile (S2) result. The two variants are
// instantiations of the same source; they need not agree in rho_hat when the compiler contracts
// them differently (model M2 allows that), so only the contraction-independent quantities are
// required to be bit-equal: the norms, kappa_hat and the returned R. Differences in rho_hat or in
// the status are counted, not failed (they are reported under the .contraction_sensitive key).
template <class T>
cert::Out<T> eval_both(const std::string& key, const Mode& mode, const T* B, const T* N, int e, T maxCond,
                       bool checkExp, bool fma, const T* m = nullptr) {
    cert::Out<T> a, b;
    {
        ModeGuard g(mode);
        a = cert::run_cert(B, N, e, maxCond, checkExp, true, fma);
        b = cert::run_cert(B, N, e, maxCond, checkExp, false, fma);
    }
    auto same = [](T x, T y) { return std::memcmp(&x, &y, sizeof(T)) == 0; };
    bool norms = (a.normsReached == b.normsReached);
    if (norms && a.normsReached)
        norms = same(a.beta, b.beta) && same(a.nu, b.nu) && same(a.kappa, b.kappa);
    check(key + ".vol_eq_plain_norms", norms, "volatile and non-volatile variants differ in beta/nu/kappa");
    if (a.rescaleReached && b.rescaleReached) {
        bool rr = true;
        for (int i = 0; i < 16; ++i)
            rr = rr && same(a.R[i], b.R[i]);
        check(key + ".vol_eq_plain_R", rr, "volatile and non-volatile variants differ in the returned R");
    }
    const bool rhoSame = a.residualReached == b.residualReached && (!a.residualReached || same(a.rho, b.rho));
    if (!rhoSame || a.status != b.status)
        ++g_variant_diff[key.substr(0, key.find('.', key.find('.') + 1))];
    Agg scratch;
    verify<T>(key + ".plainvariant", mode, B, N, m, e, b, scratch);
    return a;
}

const char* tname(float) {
    return "f32";
}
const char* tname(double) {
    return "f64";
}

// ---------------------------------------------------------------- B1
template <class T>
void expect_case(const std::string& id, const T* B, const T* N, const T* m, int e, T maxCond, Status expected,
                 bool anyNotAccept = false) {
    for (const Mode& mode : kModes) {
        if (!mode_available(mode))
            continue;
        const std::string key = std::string("B1.") + tname(T()) + "." + id + "." + mode.name;
        Agg agg;
        const cert::Out<T> o = eval_both<T>(key, mode, B, N, e, maxCond, true, false, m);
        if (anyNotAccept)
            check(key + ".not_accepted", o.status != Status::Accept,
                  std::string("ACCEPTED: contradicts exactness, status=") + cert::name(o.status));
        else
            check(key + ".status", o.status == expected,
                  std::string("expected ") + cert::name(expected) + " got " + cert::name(o.status));
        verify<T>(key, mode, B, N, m, e, o, agg);
        info(key, std::string("status=") + cert::name(o.status));
    }
}

template <class T>
void b1() {
    const T big = std::numeric_limits<T>::max();
    const int p = PREC<T>();
    T I[16] = {}, Z[16] = {};
    for (int i = 0; i < 4; ++i)
        I[5 * i] = 1;
    {
        T N[16];
        for (int i = 0; i < 16; ++i)
            N[i] = I[i];
        expect_case<T>("identity", I, N, I, 0, big, Status::Accept);
        for (int i = 0; i < 16; ++i)
            N[i] = I[i] * T(0.5);
        expect_case<T>("N_half_I_rho_eq_half", I, N, I, 0, big, Status::Accept);
        const T below = T(0.5) - std::ldexp(T(1), -p);  // 1 - below = 0.5 + 2^-p, representable
        for (int i = 0; i < 16; ++i)
            N[i] = I[i] * below;
        expect_case<T>("N_just_below_half_rho_gt_half", I, N, I, 0, big, Status::RejResidual);
        expect_case<T>("N_zero_residual_is_minus_I", I, Z, I, 0, big, Status::RejResidual);
        for (int i = 0; i < 16; ++i)
            N[i] = I[i];
        N[1] = std::numeric_limits<T>::quiet_NaN();
        expect_case<T>("N_nan", I, N, I, 0, big, Status::RejNonFiniteN);
        N[1] = std::numeric_limits<T>::infinity();
        expect_case<T>("N_inf", I, N, I, 0, big, Status::RejNonFiniteN);
        for (int i = 0; i < 16; ++i)
            N[i] = I[i];
        expect_case<T>("maxCondition_below_kappa", I, N, I, 0, T(0.5), Status::RejMaxCond);
        T B15[16];
        for (int i = 0; i < 16; ++i)
            B15[i] = I[i] * T(1.5);
        N[2] = big;
        expect_case<T>("kappa_overflows", B15, N, B15, 0, big, Status::RejKappaNonFinite);
    }
    // F1 and the audit's singular examples X1, X2, X3, X9 (CLOSURE_STAGES_1_2.md section 6)
    const T t = std::ldexp(T(1), sizeof(T) == 4 ? -30 : -60);
    const T g2 = std::ldexp(T(1), sizeof(T) == 4 ? -40 : -80);
    T X1[16] = {1, 1, 0, 0, 0, 0, 1, t, 1, 1, 0, 0, 0, 0, 1, 1};
    T F2[16] = {1, 1, 0, -g2, 0, 0, 1, t, 1, 1, 0, 0, 0, 1, 1, 1};
    T F3[16] = {1, 1, 0, -t, 0, 0, 1, t, 1, 1, 0, 0, 0, 1, 1, 1};
    for (const char* nm : {"X1", "X2", "X3"}) {
        const T* B = (nm[1] == '1') ? X1 : (nm[1] == '2') ? F2 : F3;
        expect_case<T>(std::string(nm) + "_N_zero", B, Z, B, 0, big, Status::RejResidual);
        expect_case<T>(std::string(nm) + "_N_identity", B, I, B, 0, big, Status::RejResidual);
        T N[16];
        if (cand_N<T>(B, N)) {  // X2/X3 are nonsingular: accurate N has |N| about 1/g, far above the guard
            expect_case<T>(std::string(nm) + "_N_gauss", B, N, B, 0, big, Status::RejGuard);
        }
    }
    {  // X9: rank 2, rows r0 r1 r0 r1
        const long long w = sizeof(T) == 4 ? 14 : 28;
        const long long n0f[4] = {16384, 26995, 21327, 29321}, n1f[4] = {0, 18757, 19468, 28366};
        const long long n0d[4] = {268435456, 442291847, 349421990, 480404705},
                        n1d[4] = {0, 307324390, 318971138, 464763199};
        T X9[16];
        for (int j = 0; j < 4; ++j) {
            const T a =
                static_cast<T>(std::ldexp(static_cast<double>(sizeof(T) == 4 ? n0f[j] : n0d[j]), -static_cast<int>(w)));
            const T b =
                static_cast<T>(std::ldexp(static_cast<double>(sizeof(T) == 4 ? n1f[j] : n1d[j]), -static_cast<int>(w)));
            X9[j] = a;
            X9[4 + j] = b;
            X9[8 + j] = a;
            X9[12 + j] = b;
        }
        expect_case<T>("X9_N_zero", X9, Z, X9, 0, big, Status::RejResidual);
        expect_case<T>("X9_N_identity", X9, I, X9, 0, big, Status::RejResidual);
        // regularized inverse (B + delta*I)^-1: the null space leaves a residual of -1
        Rng r{0x1234};
        for (int k = 0; k < 8; ++k) {
            double Bd[16], X[16];
            const double dl = std::ldexp(1.0, -(4 + 3 * k));
            for (int i = 0; i < 16; ++i)
                Bd[i] = static_cast<double>(X9[i]) + ((i % 5 == 0) ? dl : 0.0);
            if (!inv_d(Bd, X))
                continue;
            T N[16];
            for (int i = 0; i < 16; ++i)
                N[i] = static_cast<T>(X[i]);
            expect_case<T>("X9_N_regularized_" + std::to_string(k), X9, N, X9, 0, big, Status::RejResidual, true);
        }
    }
    // X7: m exactly singular, scaled B nonsingular. X8: m nonsingular, scaled B singular.
    {
        const int E = sizeof(T) == 4 ? 30 : 60;
        const T al = std::ldexp(T(1), EMIN<T>() - PREC<T>() + 1);  // smallest subnormal
        const T Es = std::ldexp(T(1), E);
        T m7[16] = {T(1.5) * Es, T(1.125) * Es, 0, 0, T(2) * al * Es, T(1.5) * al * Es, 0, 0, 0, 0, Es, 0, 0, 0, 0, Es};
        T m8[16] = {};
        m8[0] = std::ldexp(T(1), sizeof(T) == 4 ? 10 : 60);
        m8[5] = std::ldexp(T(1), sizeof(T) == 4 ? -140 : -1020);
        m8[10] = m8[0];
        m8[15] = m8[0];
        for (int which = 7; which <= 8; ++which) {
            const T* m = (which == 7) ? m7 : m8;
            for (const Mode& mode : kModes) {
                if (!mode_available(mode))
                    continue;
                T B[16];
                int e = 0;
                {
                    ModeGuard g(mode);
                    cert::prep_scale(m, B, &e);
                }
                T N[16];
                const bool have = cand_N<T>(B, N);
                if (!have)
                    for (int i = 0; i < 16; ++i)
                        N[i] = I[i];
                Agg agg;
                const std::string key =
                    std::string("B1.") + tname(T()) + (which == 7 ? ".X7_m_singular." : ".X8_B_singular.") + mode.name;
                const cert::Out<T> o = eval_both<T>(key, mode, B, N, e, big, true, false, m);
                check(key + ".not_accepted", o.status != Status::Accept,
                      std::string("ACCEPTED: contradicts exact singularity of m or B, status=") + cert::name(o.status));
                verify<T>(key, mode, B, N, m, e, o, agg);
                info(key, std::string("e=") + std::to_string(e) + " cand_N=" + (have ? "gauss" : "identity-fallback") +
                              " status=" + cert::name(o.status));
            }
        }
    }
    // random exactly singular matrices (rank 1..3), regularized-inverse N: never accepted
    {
        Rng r{0xB1B1u + (sizeof(T) == 4 ? 0 : 7)};
        for (const Mode& mode : kModes) {
            if (!mode_available(mode))
                continue;
            long acc = 0, trials = 0, hist[8] = {};
            for (int tr = 0; tr < 1500; ++tr) {
                const int rank = r.range(1, 3);
                double U[4][3], V[3][4], Bd[16];
                for (auto& row : U)
                    for (double& x : row)
                        x = r.range(-3, 3);
                for (auto& row : V)
                    for (double& x : row)
                        x = r.range(-3, 3);
                double mx = 0;
                for (int i = 0; i < 4; ++i)
                    for (int j = 0; j < 4; ++j) {
                        double s = 0;
                        for (int k = 0; k < rank; ++k)
                            s += U[i][k] * V[k][j];
                        Bd[4 * i + j] = s;
                        mx = std::max(mx, std::fabs(s));
                    }
                if (mx == 0)
                    continue;
                const int sc = -std::ilogb(mx);  // scale max element into [1,2): exact power of two
                T B[16];
                for (int i = 0; i < 16; ++i)
                    B[i] = static_cast<T>(std::ldexp(Bd[i], sc));
                double Bn[16], X[16];
                const double dl = std::ldexp(1.0, -r.range(3, 30));
                for (int i = 0; i < 16; ++i)
                    Bn[i] = static_cast<double>(B[i]) + ((i % 5 == 0) ? dl : 0.0);
                if (!inv_d(Bn, X))
                    continue;
                T N[16];
                for (int i = 0; i < 16; ++i)
                    N[i] = static_cast<T>(X[i]);
                const std::string key = std::string("B1.") + tname(T()) + ".random_singular." + mode.name;
                Agg agg;
                const cert::Out<T> o = eval_both<T>(key, mode, B, N, 0, big, true, false, B);
                ++trials;
                if (o.status == Status::Accept)
                    ++acc;
                ++hist[static_cast<int>(o.status)];
                check(key + ".not_accepted", o.status != Status::Accept, "ACCEPTED an exactly singular matrix");
                verify<T>(key, mode, B, N, B, 0, o, agg);
            }
            char buf[256];
            std::snprintf(buf, sizeof buf,
                          "trials=%ld accepted=%ld RejNonFiniteN=%ld RejGuard=%ld RejResidual=%ld RejMaxCond=%ld",
                          trials, acc, hist[2], hist[5], hist[6], hist[4]);
            info(std::string("B1.") + tname(T()) + ".random_singular." + mode.name, buf);
        }
    }
}

// ---------------------------------------------------------------- B2
template <class T>
void b2() {
    const int lo = cert::Traits<T>::e_lo, hi = cert::Traits<T>::e_hi;
    const T big = std::numeric_limits<T>::max();
    const int es[] = {lo - 1, lo, lo + 1, 0, hi - 1, hi, hi + 1};
    Rng r{0xB2B2u + (sizeof(T) == 4 ? 0 : 3)};
    for (const Mode& mode : kModes) {
        if (!mode_available(mode))
            continue;
        for (int eTarget : es) {
            const std::string key = std::string("B2.") + tname(T()) + ".e" + std::to_string(eTarget) + "." + mode.name;
            Agg agg;
            long accepted = 0, trials = 0, rejExp = 0;
            for (int tr = 0; tr < 150; ++tr) {
                T M[16], m[16];
                if (tr % 2 == 0)
                    gen_wellcond<T>(r, M, -30, -3);
                else
                    gen_nearsingular<T>(r, M, r.range(4, sizeof(T) == 4 ? 14 : 30), EMIN<T>() / 4, -3);
                for (int i = 0; i < 16; ++i)
                    m[i] = std::scalbn(M[i], eTarget);  // gradual environment: rounds if tiny
                T B[16];
                int e = 0;
                {
                    ModeGuard g(mode);
                    cert::prep_scale(m, B, &e);
                }
                T N[16];
                if (!cand_N<T>(B, N))
                    continue;
                const cert::Out<T> o = eval_both<T>(key, mode, B, N, e, big, true, false, m);
                ++trials;
                const bool inRange = eTarget >= lo && eTarget <= hi;
                if (!inRange) {
                    check(key + ".out_of_range_rejected", o.status == Status::RejExponent,
                          std::string("got ") + cert::name(o.status));
                    ++rejExp;
                } else {
                    check(key + ".exponent_matches", e == eTarget, "ilogb gave " + std::to_string(e));
                }
                if (o.status == Status::Accept)
                    ++accepted;
                verify<T>(key, mode, B, N, m, e, o, agg);
            }
            char buf[256];
            std::snprintf(buf, sizeof buf,
                          "trials=%ld accepted=%ld rejExponent=%ld max_exact_rho(accepted)=%.3g max_exact_rho(all "
                          "reached, incl. rejected)=%.3g max_exact_mR_minus_I(accepted, in range)=%.3g",
                          trials, accepted, rejExp, agg.maxRhoAcc, agg.maxRho, agg.maxMR);
            info(key, buf);
            if (eTarget >= lo && eTarget <= hi)
                info(key + ".in_range_acceptance", std::to_string(accepted) + " of " + std::to_string(trials) +
                                                       " accepted (a rejection of an invertible input is a permitted "
                                                       "false rejection, not a contradiction)");
        }
        // informational: what happens outside the range if the exponent check were absent
        for (int eTarget : {lo - 1, lo - 4, hi + 1, hi + 4}) {
            long trials = 0, accepted = 0, viol = 0;
            double worst = 0;
            for (int tr = 0; tr < 100; ++tr) {
                T M[16], m[16];
                gen_wellcond<T>(r, M, -30, -3);
                for (int i = 0; i < 16; ++i)
                    m[i] = std::scalbn(M[i], eTarget);
                T B[16];
                int e = 0;
                {
                    ModeGuard g(mode);
                    cert::prep_scale(m, B, &e);
                }
                T N[16];
                if (!cand_N<T>(B, N))
                    continue;
                cert::Out<T> o;
                {
                    ModeGuard g(mode);
                    o = cert::run_cert(B, N, e, big, false, true, false);
                }
                ++trials;
                if (o.status == Status::Accept) {
                    ++accepted;
                    Q best;
                    for (int i = 0; i < 4; ++i) {
                        Q row;
                        for (int j = 0; j < 4; ++j) {
                            Q acc;
                            for (int k = 0; k < 4; ++k)
                                acc = acc + exact(m[4 * i + k]) * exact(o.R[4 * k + j]);
                            if (i == j)
                                acc = acc - Q(1);
                            row = row + qabs(acc);
                        }
                        if (i == 0 || row > best)
                            best = row;
                    }
                    worst = std::max(worst, qtod(best));
                    if (best >= Q(1))
                        ++viol;
                }
            }
            char buf[200];
            std::snprintf(
                buf, sizeof buf,
                "exponent check DISABLED: trials=%ld accepted=%ld accepted_with_||mR-I||>=1: %ld worst ||mR-I||=%.3g",
                trials, accepted, viol, worst);
            info(std::string("B2info.") + tname(T()) + ".e" + std::to_string(eTarget) + "." + mode.name, buf);
        }
    }
    // draft section 4.5 counterexample: m = [[2l,l],[l,l/2]] (+) 2l*I2, exactly singular, e = emin+1 (outside)
    const T lam = std::ldexp(T(1), EMIN<T>());
    T m[16] = {2 * lam, lam, 0, 0, lam, lam / 2, 0, 0, 0, 0, 2 * lam, 0, 0, 0, 0, 2 * lam};
    for (const Mode& mode : kModes) {
        if (!mode_available(mode))
            continue;
        T B[16];
        int e = 0;
        {
            ModeGuard g(mode);
            cert::prep_scale(m, B, &e);
        }
        T N[16];
        const bool have = cand_N<T>(B, N);
        {                              // does the platform scalbn honour DAZ / FTZ? inputs come from volatile objects
            volatile T sub = lam / 2;  // subnormal input
            volatile T nrm = std::ldexp(T(1), EMIN<T>() + 4);
            T r1, r2;
            {
                ModeGuard g(mode);
                r1 = cert::scalbn_probe(static_cast<T>(sub), -e);
                r2 = cert::scalbn_probe(static_cast<T>(nrm), -8);
            }
            char bb[200];
            std::snprintf(bb, sizeof bb,
                          "scalbn(subnormal 2^%d, %d) = %.6g (0 would mean DAZ flushed it; 2^%d expected otherwise); "
                          "scalbn(2^%d, -8) = %.6g (0 would mean FTZ flushed the subnormal result)",
                          EMIN<T>() - 1, -e, static_cast<double>(r1), EMIN<T>() - 1 - e, EMIN<T>() + 4,
                          static_cast<double>(r2));
            info(std::string("B2scalbn.") + tname(T()) + "." + mode.name, bb);
        }
        if (!have) {
            info(std::string("B2cx.") + tname(T()) + "." + mode.name,
                 "B singular in this mode: no candidate N (Gauss pivot 0)");
            continue;
        }
        cert::Out<T> on, off;
        {
            ModeGuard g(mode);
            on = cert::run_cert(B, N, e, big, true, true, false);
            off = cert::run_cert(B, N, e, big, false, true, false);
        }
        const std::string key = std::string("B2cx.") + tname(T()) + "." + mode.name;
        check(key + ".check_on_rejects", on.status == Status::RejExponent,
              std::string("exponent check on: ") + cert::name(on.status));
        info(key,
             std::string("e=") + std::to_string(e) + " check ON: " + cert::name(on.status) +
                 "; check OFF: " + cert::name(off.status) +
                 " (m is exactly singular; Accept with the check off is the draft's predicted DAZ counterexample)");
    }
}

// ---------------------------------------------------------------- B3
template <class T>
void b3() {
    const int p = PREC<T>();
    const int gk = (sizeof(T) == 4) ? 19 : 48;  // guard = 2^gk = 1/(16 eps)
    const T big = std::numeric_limits<T>::max();
    const T G = std::ldexp(T(1), gk);
    check(std::string("B3.") + tname(T()) + ".guard_constant", T(1) / (T(16) * std::numeric_limits<T>::epsilon()) == G,
          "1/(16 eps) != 2^gk");
    for (const Mode& mode : kModes) {
        if (!mode_available(mode))
            continue;
        for (int pos = 1; pos <= 3; ++pos) {
            T B[16] = {}, N[16] = {};
            B[0] = 1;
            N[0] = 1;
            for (int i = 1; i < 4; ++i) {
                B[5 * i] = std::ldexp(T(1), -gk);
                N[5 * i] = G;
            }
            const std::string key = std::string("B3.") + tname(T()) + ".pos" + std::to_string(pos) + "." + mode.name;
            Agg agg;
            cert::Out<T> o = eval_both<T>(key + ".at_guard", mode, B, N, 0, big, true, false);
            check(key + ".at_guard.accepts", o.status == Status::Accept && o.kappa == G,
                  std::string("kappa_hat=2^gk: ") + cert::name(o.status));
            verify<T>(key + ".at_guard", mode, B, N, B, 0, o, agg);
            const T up = std::nextafter(G, std::numeric_limits<T>::infinity());
            N[5 * pos] = up;
            o = eval_both<T>(key + ".above_guard", mode, B, N, 0, big, true, false);
            check(key + ".above_guard.rejects_guard", o.status == Status::RejGuard,
                  std::string("got ") + cert::name(o.status));
            N[5 * pos] = std::nextafter(G, T(0));
            o = eval_both<T>(key + ".below_guard", mode, B, N, 0, big, true, false);
            check(key + ".below_guard.accepts", o.status == Status::Accept, std::string("got ") + cert::name(o.status));
            verify<T>(key + ".below_guard", mode, B, N, B, 0, o, agg);
            // maxCondition above the guard does not widen acceptance (spec: guard is independent of maxCondition)
            N[5 * pos] = up;
            o = eval_both<T>(key + ".above_guard_big_maxCond", mode, B, N, 0, big, true, false);
            check(key + ".maxCond_does_not_widen", o.status == Status::RejGuard,
                  std::string("got ") + cert::name(o.status));
        }
        // huge / saturated N entries
        T I[16] = {};
        for (int i = 0; i < 4; ++i)
            I[5 * i] = 1;
        const std::string key = std::string("B3.") + tname(T()) + ".huge." + mode.name;
        T N[16];
        for (int i = 0; i < 16; ++i)
            N[i] = I[i];
        N[1] = big;
        check(key + ".fltmax_entry_beta1",
              eval_both<T>(key + "a", mode, I, N, 0, big, true, false).status == Status::RejGuard,
              "FLT_MAX entry, ||B||=1 must hit the guard");
        T B15[16];
        for (int i = 0; i < 16; ++i)
            B15[i] = I[i] * T(1.5);
        check(key + ".fltmax_entry_beta1p5",
              eval_both<T>(key + "b", mode, B15, N, 0, big, true, false).status == Status::RejKappaNonFinite,
              "kappa overflow must reject");
        N[1] = std::ldexp(T(1), sizeof(T) == 4 ? 100 : 900);
        check(key + ".2pow_big_entry",
              eval_both<T>(key + "c", mode, I, N, 0, big, true, false).status == Status::RejGuard,
              "large entry must hit the guard");
        N[1] = std::numeric_limits<T>::infinity();
        check(key + ".inf_entry",
              eval_both<T>(key + "d", mode, I, N, 0, big, true, false).status == Status::RejNonFiniteN,
              "inf entry must reject");
        (void)p;
    }
}

// ---------------------------------------------------------------- B4 / B5 / B6
template <class T>
void b456() {
    const T big = std::numeric_limits<T>::max();
    for (const Mode& mode : kModes) {
        if (!mode_available(mode))
            continue;
        Rng r{0xB456u + (sizeof(T) == 4 ? 0 : 5)};
        // B4: subnormal-heavy inputs
        {
            const std::string key = std::string("B4.") + tname(T()) + "." + mode.name;
            Agg agg;
            long hist[8] = {}, subB = 0, subN = 0, trials = 0;
            for (int tr = 0; tr < 2000; ++tr) {
                T B[16], N[16];
                gen_subnormal<T>(r, B);
                if (!cand_N<T>(B, N))
                    continue;
                for (int i = 0; i < 16; ++i) {
                    if (B[i] != 0 && std::fabs(B[i]) < std::numeric_limits<T>::min()) {
                        ++subB;
                        break;
                    }
                }
                for (int i = 0; i < 16; ++i) {
                    if (N[i] != 0 && std::fabs(N[i]) < std::numeric_limits<T>::min()) {
                        ++subN;
                        break;
                    }
                }
                const cert::Out<T> o = eval_both<T>(key, mode, B, N, 0, big, true, false, B);
                ++trials;
                ++hist[static_cast<int>(o.status)];
                verify<T>(key, mode, B, N, B, 0, o, agg);
            }
            char buf[300];
            std::snprintf(buf, sizeof buf,
                          "trials=%ld with_subnormal_B=%ld with_subnormal_N=%ld accepted=%ld RejGuard=%ld "
                          "RejResidual=%ld max_exact_rho(accepted)=%.6g max_exact_rho(all reached)=%.6g",
                          trials, subB, subN, hist[0], hist[5], hist[6], agg.maxRhoAcc, agg.maxRho);
            info(key, buf);
        }
        // B5/B6: residual-targeted N = (1-t) inv(B), t in [0.2,0.8]: crosses the rho_hat = 1/2 threshold.
        // Plain (written expression, contraction per build flags) versus explicit Fma versus an M1 reference.
        {
            const std::string base = std::string("B5.") + tname(T()) + "." + mode.name;
            Agg aP, aF;
            long diffPF = 0, diffPR = 0, diffFR = 0, trials = 0, accP = 0, accF = 0, edge = 0;
            for (int tr = 0; tr < 3000; ++tr) {
                T B[16], N[16];
                if (tr % 3 == 2)
                    gen_subnormal<T>(r, B);
                else
                    gen_wellcond<T>(r, B, -20 + r.range(0, 12), -3);
                const double t = 0.2 + 0.6 * r.u01();
                if (!cand_N<T>(B, N, 1.0 - t))
                    continue;
                const cert::Out<T> oP = eval_both<T>(base + ".plain", mode, B, N, 0, big, true, false, B);
                const cert::Out<T> oF = eval_both<T>(base + ".fma", mode, B, N, 0, big, true, true, B);
                T refRho;
                {
                    ModeGuard g(mode);
                    refRho = cert::ref_m1_rho(B, N);
                }
                ++trials;
                if (oP.residualReached && oF.residualReached) {
                    if (std::memcmp(&oP.rho, &oF.rho, sizeof(T)) != 0)
                        ++diffPF;
                    if (std::memcmp(&oP.rho, &refRho, sizeof(T)) != 0)
                        ++diffPR;
                    if (std::memcmp(&oF.rho, &refRho, sizeof(T)) != 0)
                        ++diffFR;
                    if (std::fabs(static_cast<double>(oP.rho) - 0.5) < 1e-4)
                        ++edge;
                }
                if (oP.status == Status::Accept)
                    ++accP;
                if (oF.status == Status::Accept)
                    ++accF;
                verify<T>(base + ".plain", mode, B, N, B, 0, oP, aP);
                verify<T>(base + ".fma", mode, B, N, B, 0, oF, aF);
            }
            char buf[400];
            std::snprintf(buf, sizeof buf,
                          "trials=%ld accepted plain=%ld fma=%ld | rho_hat bits differ: plain!=fma %ld, plain!=M1ref "
                          "%ld, fma!=M1ref %ld | near-threshold(|rho-.5|<1e-4) %ld | max exact rho of ACCEPTED "
                          "plain=%.6f fma=%.6f (all reached, incl. rejected: %.6f)",
                          trials, accP, accF, diffPF, diffPR, diffFR, edge, aP.maxRhoAcc, aF.maxRhoAcc, aP.maxRho);
            info(std::string("B6.") + tname(T()) + "." + mode.name, buf);
        }
    }
}

// ---------------------------------------------------------------- B8 (behavioural part)
template <class T>
void gen_probe(Rng& r, cert::ProbeIn<T>& in, bool sub) {
    const int ka = sub ? (EMIN<T>() + 12) / 2 : 0;
    for (int i = 0; i < 16; ++i) {
        in.a[i] = mag<T>(r, ka - 2, ka + 2);
        in.b[i] = mag<T>(r, ka - 2, ka + 2);
        in.c[i] = mag<T>(r, ka - 2, ka + 2);
        in.e2[i] =
            static_cast<T>(-static_cast<double>(in.a[i]) * static_cast<double>(in.b[i]) / static_cast<double>(in.c[i]));
        in.e2[i] = static_cast<T>(in.e2[i] * (1.0 + (r.u01() - 0.5) * std::ldexp(1.0, -PREC<T>() + 2)));
    }
    in.d = mag<T>(r, -2, 2, false);
    in.e = r.range(-5, 5);
    for (int i = 0; i < 16; ++i)
        in.m[i] = mag<T>(r, in.e - 8, in.e);
}

template <class T>
void b8_behaviour() {
    Rng r{0xB8B8u + (sizeof(T) == 4 ? 0 : 9)};
    for (const Mode& mode : kModes) {
        if (!mode_available(mode))
            continue;
        for (int cls = 0; cls < 2; ++cls)
            for (int vol = 1; vol >= 0; --vol) {
                const std::string key = std::string("B8.") + tname(T()) + (cls ? ".subnormalN" : ".normalN") +
                                        (vol ? ".volatile." : ".plain.") + mode.name;
                long trials = 0, mism = 0, shortReads = 0, nSub = 0, fusedDiffers = 0;
                for (int tr = 0; tr < 1000; ++tr) {
                    cert::ProbeIn<T> in;
                    gen_probe<T>(r, in, cls == 1);
                    cert::Rec<T> rec;
                    {
                        ModeGuard g(mode);
                        cert::hook_trial(in, vol != 0, &rec);
                    }
                    ++trials;
                    mism += rec.mismatches();
                    if (rec.reads() != 4 * 16 + 2 * 16)
                        ++shortReads;
                    for (int i = 0; i < 16; ++i) {
                        const T v = std::bit_cast<T>(static_cast<typename cert::Traits<T>::U>(rec.prodN[i]));
                        if (v != T(0) && std::fabs(v) < std::numeric_limits<T>::min()) {
                            ++nSub;
                            break;
                        }
                    }
                    // negative control, independent of build flags: explicit fused vs explicit unfused evaluation
                    T nf[16], nu[16];
                    {
                        ModeGuard g(mode);
                        cert::standin_fused(in, nf);
                        cert::standin_unfused(in, nu);
                    }
                    bool differs = false;
                    for (int i = 0; i < 16; ++i)
                        if (std::memcmp(&nf[i], &nu[i], sizeof(T)) != 0)
                            differs = true;
                    if (differs)
                        ++fusedDiffers;
                }
                check(key + ".no_read_differs_from_stored", mism == 0,
                      std::to_string(mism) + " (consumer,element) reads differ from the stored pattern");
                check(key + ".all_consumers_ran", shortReads == 0,
                      std::to_string(shortReads) + " trials where not every consumer read its elements");
                char buf[260];
                std::snprintf(buf, sizeof buf,
                              "trials=%ld mismatching_reads=%ld trials_with_subnormal_stored_N=%ld | negative control: "
                              "fused!=unfused in %ld of %ld trials",
                              trials, mism, nSub, fusedDiffers, trials);
                info(key, buf);
                if (vol == 1 && cls == 0 && std::strcmp(mode.name, "gradual") == 0)
                    check(std::string("B8.") + tname(T()) + ".control_has_power", fusedDiffers > 0,
                          "fused and unfused evaluation never differed: the test could not detect re-evaluation");
            }
    }
    // comparator self-test: a synthetic re-evaluation (consumer 1 reads the unfused pattern) must be flagged
    {
        cert::ProbeIn<T> in;
        gen_probe<T>(r, in, false);
        cert::Rec<T> rec;
        cert::hook_trial(in, true, &rec);
        check(std::string("B8.") + tname(T()) + ".comparator_self_test_clean", rec.mismatches() == 0,
              "baseline record not clean");
        rec.n[1][3] ^= 1;  // flip one bit of one consumer's recorded read
        check(std::string("B8.") + tname(T()) + ".comparator_self_test_detects", rec.mismatches() == 1,
              "flipped bit not detected");
    }
}

// the out-of-line production-shaped probes (also what the generated-code inspection looks at)
template <class T, class F1, class F2>
void probe_selftest(F1 volProbe, F2 plainProbe) {
    Rng r{0x9999u + (sizeof(T) == 4 ? 0 : 1)};
    for (const Mode& mode : kModes) {
        if (!mode_available(mode))
            continue;
        long same = 0, total = 0;
        for (int tr = 0; tr < 300; ++tr) {
            cert::ProbeIn<T> in;
            gen_probe<T>(r, in, tr % 2 == 1);
            cert::Out<T> a{}, b{};
            {
                ModeGuard g(mode);
                volProbe(&in, std::numeric_limits<T>::max(), &a);
                plainProbe(&in, std::numeric_limits<T>::max(), &b);
            }
            ++total;
            if (a.status == b.status && std::memcmp(&a.rho, &b.rho, sizeof(T)) == 0 &&
                std::memcmp(&a.kappa, &b.kappa, sizeof(T)) == 0 &&
                (!a.rescaleReached || std::memcmp(a.R, b.R, sizeof(T) * 16) == 0))
                ++same;
        }
        check(std::string("B8.") + tname(T()) + ".probe_vol_eq_plain." + mode.name, same == total,
              std::to_string(total - same) + " of " + std::to_string(total) + " trials differ");
    }
}

}  // namespace

int main(int argc, char** argv) {
    std::string only;
    for (int i = 1; i < argc; ++i)
        if (std::strcmp(argv[i], "--only") == 0 && i + 1 < argc)
            only = argv[++i];
    std::printf("BANNER harness=cert config=%s\nBANNER flags=%s\n", ME_CONFIG_NAME, ME_FLAGS_STR);
#if defined(_MSC_VER)
    std::printf("BANNER compiler=MSVC _MSC_VER=%d _MSC_FULL_VER=%d\n", static_cast<int>(_MSC_VER),
                static_cast<int>(_MSC_FULL_VER));
#elif defined(__clang__)
    std::printf("BANNER compiler=Clang %s\n", __VERSION__);
#else
    std::printf("BANNER compiler=GCC %s\n", __VERSION__);
#endif
    std::printf("BANNER FLT_EVAL_METHOD=%d ME_X64=%d\n", static_cast<int>(FLT_EVAL_METHOD), ME_X64);
#if defined(_M_FP_CONTRACT) || defined(__FP_FAST_FMAF)
    std::printf("BANNER contraction-macro defined\n");
#endif
    auto want = [&](const char* s) { return only.empty() || only == s; };
    if (want("B1")) {
        b1<float>();
        b1<double>();
    }
    if (want("B2")) {
        b2<float>();
        b2<double>();
    }
    if (want("B3")) {
        b3<float>();
        b3<double>();
    }
    if (want("B456")) {
        b456<float>();
        b456<double>();
    }
    if (want("B8")) {
        b8_behaviour<float>();
        b8_behaviour<double>();
        probe_selftest<float>(probe_f32_vol, probe_f32_plain);
        probe_selftest<double>(probe_f64_vol, probe_f64_plain);
    }
    for (const auto& [k, v] : g_cells)
        std::printf("CELL %s run=%ld fail=%ld\n", k.c_str(), v.run, v.fail);
    for (const auto& [k, v] : g_variant_diff)
        std::printf("INFO variant_diff.%s volatile-vs-plain evaluations differing in rho_hat bits or status: %ld\n",
                    k.c_str(), v);
    for (const auto& [k, v] : g_info)
        std::printf("INFO %s %s\n", k.c_str(), v.c_str());
    long run = 0;
    for (const auto& [k, v] : g_cells)
        run += v.run;
    std::printf("SUMMARY config=%s checks=%ld failures=%ld cells=%zu\n", ME_CONFIG_NAME, run, g_total_fail,
                g_cells.size());
    return g_total_fail == 0 ? 0 : 1;
}
