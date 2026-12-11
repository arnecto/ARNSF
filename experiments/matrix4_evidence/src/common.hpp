// SPDX-License-Identifier: Apache-2.0
// Shared helpers of the experimental evidence harness (not production code).
#pragma once

#include <bit>
#include <cfenv>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

#include "build_info.hpp"

#if defined(_MSC_VER)
#define ME_NOINLINE __declspec(noinline)
#else
#define ME_NOINLINE __attribute__((noinline))
#endif

#if defined(_M_X64) || defined(__x86_64__)
#define ME_X64 1
#include <xmmintrin.h>
#else
#define ME_X64 0
#endif

namespace me {

inline std::uint32_t bits(float x) {
    return std::bit_cast<std::uint32_t>(x);
}
inline float from_bits(std::uint32_t b) {
    return std::bit_cast<float>(b);
}

// MXCSR bit masks (x86-64 SSE). Only meaningful when ME_X64 == 1.
inline constexpr unsigned kFtz = 0x8000u;
inline constexpr unsigned kDaz = 0x0040u;
inline constexpr unsigned kRcMask = 0x6000u;
inline constexpr unsigned kRcNearest = 0x0000u;
inline constexpr unsigned kRcDown = 0x2000u;
inline constexpr unsigned kRcUp = 0x4000u;
inline constexpr unsigned kRcZero = 0x6000u;

#if ME_X64
inline unsigned get_mxcsr() {
    return _mm_getcsr();
}
// Sets the given MXCSR value for the lifetime of the object, then restores
// the previous value. The exception-mask bits are preserved from the saved value.
class MxcsrGuard {
public:
    explicit MxcsrGuard(unsigned ftz_daz_rc) : saved_(_mm_getcsr()) {
        const unsigned keep = saved_ & ~(kFtz | kDaz | kRcMask);
        _mm_setcsr(keep | ftz_daz_rc);
    }
    ~MxcsrGuard() { _mm_setcsr(saved_); }
    MxcsrGuard(const MxcsrGuard&) = delete;
    MxcsrGuard& operator=(const MxcsrGuard&) = delete;

private:
    unsigned saved_;
};
#endif

inline const char* compiler_id() {
#if defined(_MSC_VER) && !defined(__clang__)
    return "MSVC";
#elif defined(__clang__)
    return "Clang";
#elif defined(__GNUC__)
    return "GCC";
#else
    return "unknown";
#endif
}

inline void print_banner(const char* program) {
    std::printf("BANNER program=%s config=%s\n", program, ME_CONFIG_NAME);
#if defined(_MSC_VER)
    std::printf("BANNER compiler=%s _MSC_VER=%d _MSC_FULL_VER=%d _MSVC_LANG=%ld\n", compiler_id(),
                static_cast<int>(_MSC_VER), static_cast<int>(_MSC_FULL_VER), static_cast<long>(_MSVC_LANG));
#if defined(_MSVC_STL_VERSION)
    std::printf("BANNER _MSVC_STL_VERSION=%d\n", static_cast<int>(_MSVC_STL_VERSION));
#endif
#else
    std::printf("BANNER compiler=%s __VERSION__=%s\n", compiler_id(), __VERSION__);
#endif
#if defined(_M_X64) || defined(__x86_64__)
    std::printf("BANNER target=x86-64\n");
#elif defined(_M_ARM64) || defined(__aarch64__)
    std::printf("BANNER target=AArch64\n");
#else
    std::printf("BANNER target=unknown\n");
#endif
#if defined(NDEBUG)
    std::printf("BANNER build_mode=NDEBUG-defined (Release-like)\n");
#else
    std::printf("BANNER build_mode=NDEBUG-not-defined (Debug-like)\n");
#endif
    std::printf("BANNER cmake_flags=[%s] debug=[%s] release=[%s] extra=[%s]\n", ME_CMAKE_CXX_FLAGS,
                ME_CMAKE_CXX_FLAGS_DEBUG, ME_CMAKE_CXX_FLAGS_RELEASE, ME_EXTRA_FLAGS_STR);
#if defined(_M_FP_PRECISE)
    std::printf("BANNER fp_model=_M_FP_PRECISE\n");
#endif
#if defined(_M_FP_STRICT)
    std::printf("BANNER fp_model=_M_FP_STRICT\n");
#endif
#if defined(_M_FP_FAST)
    std::printf("BANNER fp_model=_M_FP_FAST (unexpected)\n");
#endif
#if defined(_M_FP_CONTRACT)
    std::printf("BANNER fp_contract=_M_FP_CONTRACT defined\n");
#endif
#if defined(__AVX2__)
    std::printf("BANNER __AVX2__ defined\n");
#endif
    std::printf("BANNER FLT_EVAL_METHOD=%d is_iec559=%d radix=%d digits=%d\n", static_cast<int>(FLT_EVAL_METHOD),
                std::numeric_limits<float>::is_iec559 ? 1 : 0, std::numeric_limits<float>::radix,
                std::numeric_limits<float>::digits);
#if ME_X64
    std::printf("BANNER mxcsr=0x%04x (FTZ=%d DAZ=%d RC=0x%04x)\n", get_mxcsr(), (get_mxcsr() & kFtz) != 0,
                (get_mxcsr() & kDaz) != 0, get_mxcsr() & kRcMask);
#endif
    std::printf("BANNER fegetround=%d (FE_TONEAREST=%d)\n", std::fegetround(), FE_TONEAREST);
}

}  // namespace me
