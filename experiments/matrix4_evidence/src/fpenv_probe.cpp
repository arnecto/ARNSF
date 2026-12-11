// SPDX-License-Identifier: Apache-2.0
//
// EXPERIMENTAL EVIDENCE HARNESS (not production code, no Matrix4 implementation).
//
// Observes, for the compiler, standard library and CPU that build and run this
// file: how compiled code responds to the runtime rounding mode, to FTZ and DAZ,
// whether a*b+c is contracted, and how std::scalbn / std::ilogb behave.
// Every line is an observation on one configuration. Nothing here is a proof
// and nothing is portable evidence.

#include <algorithm>
#include <cstdlib>
#include <random>
#include <string>

#include "common.hpp"

#if ME_X64
#include <immintrin.h>
#endif

namespace {

using me::bits;

// ---- rounding-mode probe, outside and inside a region where fenv access is declared ----
#if defined(_MSC_VER)
#pragma fenv_access(off)
#endif
ME_NOINLINE float add_off(float a, float b) {
    return a + b;
}
ME_NOINLINE float mul_off(float a, float b) {
    return a * b;
}
ME_NOINLINE float div_off(float a, float b) {
    return a / b;
}
#if defined(_MSC_VER)
#pragma fenv_access(on)
#endif
ME_NOINLINE float add_on(float a, float b) {
    return a + b;
}
ME_NOINLINE float mul_on(float a, float b) {
    return a * b;
}
ME_NOINLINE float div_on(float a, float b) {
    return a / b;
}
#if defined(_MSC_VER)
#pragma fenv_access(off)
#endif

struct Rc {
    const char* name;
    int fe;
    unsigned mxcsr;
};
const Rc kRc[] = {{"RN", FE_TONEAREST, me::kRcNearest},
                  {"RD", FE_DOWNWARD, me::kRcDown},
                  {"RU", FE_UPWARD, me::kRcUp},
                  {"RZ", FE_TOWARDZERO, me::kRcZero}};

volatile float vf_one = 1.0f;
volatile float vf_tiny = 0x1p-25f;  // below half an ulp of 1.0f
volatile float vf_big = FLT_MAX;
volatile float vf_two = 2.0f;
volatile float vf_three = 3.0f;
volatile float vf_zero = 0.0f;

void probe_rounding() {
    std::printf("SECTION rounding-mode response of compiled code (runtime values)\n");
    for (const Rc& rc : kRc) {
        std::fesetround(rc.fe);
        const float one = vf_one, tiny = vf_tiny, big = vf_big, two = vf_two, three = vf_three;
        std::printf(
            "ROUND via=fesetround mode=%s fegetround_ok=%d | add_off(1,2^-25)=0x%08x add_on=0x%08x | "
            "add_off(-1,-2^-25)=0x%08x | mul_off(FLT_MAX,2)=0x%08x mul_on=0x%08x | div_off(1,3)=0x%08x div_on=0x%08x\n",
            rc.name, std::fegetround() == rc.fe, bits(add_off(one, tiny)), bits(add_on(one, tiny)),
            bits(add_off(-one, -tiny)), bits(mul_off(big, two)), bits(mul_on(big, two)), bits(div_off(one, three)),
            bits(div_on(one, three)));
        std::fesetround(FE_TONEAREST);
    }
#if ME_X64
    for (const Rc& rc : kRc) {
        me::MxcsrGuard g(rc.mxcsr);
        const float one = vf_one, tiny = vf_tiny, big = vf_big, two = vf_two, three = vf_three;
        std::printf(
            "ROUND via=MXCSR     mode=%s fegetround=%d | add_off(1,2^-25)=0x%08x add_on=0x%08x | "
            "add_off(-1,-2^-25)=0x%08x | mul_off(FLT_MAX,2)=0x%08x mul_on=0x%08x | div_off(1,3)=0x%08x div_on=0x%08x\n",
            rc.name, std::fegetround(), bits(add_off(one, tiny)), bits(add_on(one, tiny)), bits(add_off(-one, -tiny)),
            bits(mul_off(big, two)), bits(mul_on(big, two)), bits(div_off(one, three)), bits(div_on(one, three)));
    }
#endif
    std::printf("NOTE 0x3f800000=1.0f 0x3f800001=nextafter(1) 0x7f7fffff=FLT_MAX 0x7f800000=+inf\n");
}

// ---- FTZ / DAZ probe on scalar operations, comparisons and library calls ----
ME_NOINLINE float op_mul1(float x, float one) {
    return x * one;
}
ME_NOINLINE float op_add0(float x, float zero) {
    return x + zero;
}
ME_NOINLINE float op_div1(float x, float one) {
    return x / one;
}
ME_NOINLINE int op_gt0(float x, float zero) {
    return x > zero;
}
ME_NOINLINE int op_eq0(float x, float zero) {
    return x == zero;
}
ME_NOINLINE int op_ne0(float x, float zero) {
    return x != zero;
}
ME_NOINLINE float op_max0(float x, float zero) {
    return x > zero ? x : zero;
}
ME_NOINLINE float op_fmaxf(float x, float zero) {
    return std::fmax(x, zero);
}
ME_NOINLINE float op_fabs(float x) {
    return std::fabs(x);
}
ME_NOINLINE int op_class(float x) {
    return std::fpclassify(x);
}
ME_NOINLINE float op_sub_same(float x, float y) {
    return x - y;
}

volatile float vf_sub = 0x1p-140f;        // subnormal
volatile float vf_sub_big = 0x1.8p-127f;  // subnormal, many bits
volatile float vf_half_min = 0x1p-127f;
volatile float vf_min = FLT_MIN;
volatile float vf_tin_x = 0x1.000002p-63f;  // 2^-63 (1 + 2^-21): see tininess_pair()

void probe_flush() {
    std::printf("SECTION FTZ/DAZ response of compiled scalar code (x = 2^-140, subnormal)\n");
#if ME_X64
    const struct {
        const char* n;
        unsigned m;
    } modes[] = {{"gradual", 0}, {"ftz", me::kFtz}, {"daz", me::kDaz}, {"ftz+daz", me::kFtz | me::kDaz}};
    for (const auto& md : modes) {
        me::MxcsrGuard g(md.m);
        const float x = vf_sub, one = vf_one, zero = vf_zero, y = vf_sub_big;
        std::printf(
            "FLUSH mode=%-7s | x*1=0x%08x x+0=0x%08x x/1=0x%08x | x>0:%d x==0:%d x!=0:%d | "
            "(x>0?x:0)=0x%08x fmax(x,0)=0x%08x | fabs(x)=0x%08x fpclassify==subnormal:%d | "
            "x-x=0x%08x y-x=0x%08x\n",
            md.n, bits(op_mul1(x, one)), bits(op_add0(x, zero)), bits(op_div1(x, one)), op_gt0(x, zero),
            op_eq0(x, zero), op_ne0(x, zero), bits(op_max0(x, zero)), bits(op_fmaxf(x, zero)), bits(op_fabs(x)),
            op_class(x) == FP_SUBNORMAL, bits(op_sub_same(x, x)), bits(op_sub_same(y, x)));
    }
    // Result flush on a normal x normal -> subnormal product, and the tininess convention.
    for (const auto& md : modes) {
        me::MxcsrGuard g(md.m);
        const float half_min = vf_half_min, one = vf_one;
        const float x = vf_tin_x;
        // y chosen so that x*y = 2^-126 * (1 - 2^-46): below FLT_MIN before rounding,
        // exactly FLT_MIN after rounding to 24 bits with unbounded exponent range.
        volatile float y_v = 0x1.fffffcp-64f;  // 2^-63 (1 - 2^-23)
        const float y = y_v;
        const float xx = 0x1.000002p-63f;  // 2^-63 (1 + 2^-23)
        (void)x;
        std::printf(
            "FLUSH mode=%-7s | tiny result: 2^-127*1=0x%08x | tininess pair (1+2^-23)(1-2^-23)*2^-126 = 0x%08x "
            "(FLT_MIN=0x%08x, 0=flushed)\n",
            md.n, bits(op_mul1(half_min, one)), bits(mul_off(xx, y)), bits(FLT_MIN));
    }
#else
    std::printf("FLUSH NOT TESTED (not x86-64)\n");
#endif
}

// ---- contraction probe: is a*b+c compiled to a fused operation? ----
ME_NOINLINE float muladd(float a, float b, float c) {
    return a * b + c;
}

void probe_contraction() {
    std::printf("SECTION multiply-add contraction in compiled code\n");
    std::mt19937 rng(7);
    int fused = 0, unfused = 0, neither = 0, distinguishing = 0;
    for (int t = 0; t < 4000; ++t) {
        const float a = 1.0f + static_cast<float>(rng() >> 9) * 0x1p-23f;
        const float b = 1.0f + static_cast<float>(rng() >> 9) * 0x1p-23f;
        volatile float pv = a * b;  // rounded product
        const float c = -static_cast<float>(pv);
        const float f = std::fma(a, b, c);
        const float u = static_cast<float>(pv) + c;  // == 0 by construction
        if (bits(f) == bits(u))
            continue;  // does not distinguish
        ++distinguishing;
        const float got = muladd(a, b, c);
        if (bits(got) == bits(f))
            ++fused;
        else if (bits(got) == bits(u))
            ++unfused;
        else
            ++neither;
    }
    std::printf("CONTRACT distinguishing_triples=%d matches_fma=%d matches_separate_mul_add=%d matches_neither=%d\n",
                distinguishing, fused, unfused, neither);
}

// ---- scalbn / ilogb probe ----
const float kXs[] = {FLT_MAX,     0x1.8p-100f, FLT_MIN,         0x1.4p-126f, 0x1p-140f,
                     0x1.8p-127f, 1.0f,        0x1.123456p-30f, 0x1p-149f};
const int kNs[] = {-150, -130, -30, -1, 0, 1, 30, 130, 150};

std::string hex32(std::uint32_t v) {
    char b[16];
    std::snprintf(b, sizeof b, "0x%08x", v);
    return b;
}

// Exact value of a float from its bit pattern using integer operations only, so that the
// checker does not depend on the FTZ/DAZ state it is testing (cvtsi2sd is not affected by DAZ).
double exact_from_bits(std::uint32_t b) {
    const int ef = static_cast<int>((b >> 23) & 0xffu);
    const std::uint32_t m = b & 0x7fffffu;
    const double v = ef == 0 ? std::ldexp(static_cast<double>(static_cast<std::int32_t>(m)), -149)
                             : std::ldexp(static_cast<double>(static_cast<std::int32_t>(m | 0x800000u)), ef - 150);
    return (b >> 31) ? -v : v;
}
bool is_subnormal_bits(std::uint32_t b) {
    return ((b >> 23) & 0xffu) == 0 && (b & 0x7fffffu) != 0;
}

void probe_scalbn() {
    std::printf("SECTION std::scalbn / std::ilogb on this library\n");
#if ME_X64
    const struct {
        const char* n;
        unsigned m;
    } fm[] = {{"gradual", 0}, {"ftz", me::kFtz}, {"daz", me::kDaz}, {"ftz+daz", me::kFtz | me::kDaz}};
    for (const auto& md : fm) {
        for (const Rc& rc : kRc) {
            me::MxcsrGuard g(md.m | rc.mxcsr);
            int checked = 0, exact_fail = 0, bound_fail = 0, overflow_cases = 0;
            std::string first_fail;
            for (float x0 : kXs) {
                volatile float xv = x0;
                for (int n0 : kNs) {
                    volatile int nv = n0;
                    const float x = xv;
                    const int n = nv;
                    const float got = std::scalbn(x, n);
                    const double exact = std::ldexp(exact_from_bits(bits(x)), n);
                    if (std::fabs(exact) > static_cast<double>(FLT_MAX)) {  // exact result exceeds the finite range
                        ++overflow_cases;
                        continue;
                    }
                    ++checked;
                    const bool nin = !is_subnormal_bits(bits(x));
                    const bool nout = (exact == 0.0) || (std::fabs(exact) >= static_cast<double>(FLT_MIN));
                    if (nin && nout) {
                        if (exact_from_bits(bits(got)) != exact) {
                            ++exact_fail;
                            if (first_fail.empty())
                                first_fail = "exact-normal x_bits=" + hex32(bits(x)) + " n=" + std::to_string(n) +
                                             " got_bits=" + hex32(bits(got));
                        }
                    } else if (std::fabs(exact_from_bits(bits(got)) - exact) >
                               static_cast<double>(FLT_MIN) * std::max(1.0, std::ldexp(1.0, n))) {
                        ++bound_fail;
                        if (first_fail.empty())
                            first_fail = "bound x_bits=" + hex32(bits(x)) + " n=" + std::to_string(n) +
                                         " got_bits=" + hex32(bits(got));
                    }
                }
            }
            std::printf(
                "SCALBN env=%-7s rc=%s checked=%d exact_normal_violations=%d bound_violations=%d non_overflow_only "
                "(overflow cases skipped=%d) first_violation=[%s]\n",
                md.n, rc.name, checked, exact_fail, bound_fail, overflow_cases, first_fail.c_str());
        }
    }
    for (const Rc& rc : kRc) {
        me::MxcsrGuard g(rc.mxcsr);
        const float big = vf_big, two = vf_two;
        volatile int one_v = 1;
        std::printf(
            "SCALBN-OVERFLOW rc=%s scalbn(FLT_MAX,1)=0x%08x scalbn(-FLT_MAX,1)=0x%08x scalbn(FLT_MAX,0x7fff..)=0x%08x "
            "(0x7f7fffff=FLT_MAX 0x7f800000=+inf)\n",
            rc.name, bits(std::scalbn(big, one_v)), bits(std::scalbn(-big, one_v)),
            bits(std::scalbn(big, one_v + 1000)));
        (void)two;
    }
    for (const auto& md : fm) {
        me::MxcsrGuard g(md.m);
        volatile float s = 0x1p-140f;
        volatile float z = 0.0f;
        volatile float nrm = 0x1.8p+10f;
        std::printf("ILOGB env=%-7s ilogb(2^-140)=%d ilogb(0)=%d ilogb(1.5*2^10)=%d (FP_ILOGB0=%d)\n", md.n,
                    std::ilogb(static_cast<float>(s)), std::ilogb(static_cast<float>(z)),
                    std::ilogb(static_cast<float>(nrm)), FP_ILOGB0);
    }
#else
    std::printf("SCALBN NOT TESTED under FTZ/DAZ/rounding modes (not x86-64)\n");
#endif
}

}  // namespace

int main() {
    me::print_banner("fpenv_probe");
    probe_rounding();
    probe_flush();
    probe_contraction();
    probe_scalbn();
    std::printf("DONE fpenv_probe\n");
    return 0;
}
