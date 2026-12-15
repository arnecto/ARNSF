// SPDX-License-Identifier: Apache-2.0
//
// Regression test of assumption FA5 (to be added to TECHNICAL_SPECIFICATION §8.5.6.1 by ADR-042,
// Proposed; not yet in the specification): subnormal numbers
// are neither flushed to zero nor treated as zero, and `std::scalbn(x, n)` returns x·2ⁿ rounded to
// nearest, ties to even, also where the result lies in the subnormal range (so the error is at most
// 2^(emin−p) there, the result may be 0 or the smallest normal number, and the result is exact
// whenever it is representable). The bound S2 of §8.5.6.4 and the rows that depend on it rest on this.
//
// The expected values come from integer arithmetic only (`expectedScalbn`): the significand is shifted
// and rounded half to even. The inputs are hand-computed cases, a systematic design (every number of
// dropped bits against every tie, near-tie and carry pattern, at three exponents), every scaling of
// a set of subnormal significands, and seeded random cases. Every input goes through `volatile`, so no
// call is evaluated at compile time. The test checks the platform's `scalbn` at run time in the
// thread that runs it; it cannot show that a consumer's thread has no FTZ or DAZ, nor cover constant
// evaluation by a compiler.

#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <bit>
#include <cfenv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <vector>

#if defined(__x86_64__) || defined(_M_X64)
#include <xmmintrin.h>
#define ARNSF_TEST_HAS_MXCSR 1
#endif

static_assert(std::numeric_limits<float>::is_iec559 && std::numeric_limits<double>::is_iec559);

namespace {

using U64 = std::uint64_t;
using I64 = std::int64_t;

template <class T>
using BitsOf = std::conditional_t<sizeof(T) == 4, std::uint32_t, std::uint64_t>;

/// The binary interchange format of T (binary32 or binary64).
template <class T>
struct Format {
    static constexpr int p = std::numeric_limits<T>::digits;               // 24, 53
    static constexpr int emin = std::numeric_limits<T>::min_exponent - 1;  // −126, −1022
    static constexpr int emax = std::numeric_limits<T>::max_exponent - 1;  // 127, 1023
    static constexpr int totalBits = static_cast<int>(sizeof(T) * 8U);
    static constexpr int fieldBits = totalBits - p;  // 8, 11
    static constexpr U64 fieldMax = (U64{1} << fieldBits) - 1U;
    static constexpr U64 hidden = U64{1} << (p - 1);
    static constexpr U64 signBit = U64{1} << (totalBits - 1);
    static constexpr U64 widthMask = std::numeric_limits<BitsOf<T>>::max();
};

template <class T>
U64 bitsOf(T x) {
    return static_cast<U64>(std::bit_cast<BitsOf<T>>(x));
}

template <class T>
T fromBits(U64 bits) {
    return std::bit_cast<T>(static_cast<BitsOf<T>>(bits));
}

template <class T>
T opaque(T v) {
    volatile T t = v;
    return t;
}

int opaque(int v) {
    volatile int t = v;
    return t;
}

/// Bits of x·2ⁿ rounded to nearest, ties to even, for a finite x, by integer arithmetic only.
/// Overflow gives the infinity of the sign. Zero keeps its sign.
template <class T>
U64 expectedScalbn(U64 x, int n) {
    using F = Format<T>;
    const U64 sign = x & F::signBit;
    const U64 field = (x >> (F::p - 1)) & F::fieldMax;
    U64 m = x & (F::hidden - 1U);
    I64 k = static_cast<I64>(F::emin) - F::p + 1;  // exponent of the unit of the last place
    if (field != 0U) {
        m |= F::hidden;
        k = static_cast<I64>(field) - F::emax - F::p + 1;
    }
    if (m == 0U) {
        return sign;
    }
    const I64 e = k + n;  // |x·2ⁿ| = m·2^e exactly
    const I64 length = std::bit_width(m);
    const I64 qMin = static_cast<I64>(F::emin) - F::p + 1;
    I64 q = e + length - F::p;  // exponent of the unit of the last place of a normal result
    if (q < qMin) {
        q = qMin;  // subnormal range: fixed unit
    }
    U64 mant = 0;
    if (e >= q) {
        mant = m << (e - q);  // at most p bits: exact
    } else {
        const I64 shift = q - e;
        if (shift <= 62) {  // m < 2^53, so for a larger shift the result is below half a unit
            const U64 quotient = m >> shift;
            const U64 rest = m & ((U64{1} << shift) - 1U);
            const U64 half = U64{1} << (shift - 1);
            mant = quotient + ((rest > half || (rest == half && (quotient & 1U) != 0U)) ? 1U : 0U);
        }
    }
    if (mant == 0U) {
        return sign;
    }
    if (mant == (F::hidden << 1U)) {  // carry out of the significand
        mant = F::hidden;
        ++q;
    }
    if (mant < F::hidden) {  // subnormal (q is qMin here)
        return sign | mant;
    }
    const I64 exponentField = q + F::p - 1 + F::emax;
    if (exponentField >= static_cast<I64>(F::fieldMax)) {
        return sign | (F::fieldMax << (F::p - 1));  // infinity
    }
    return sign | (static_cast<U64>(exponentField) << (F::p - 1)) | (mant - F::hidden);
}

struct Case {
    U64 x;
    int n;
};

/// Cases for a number of dropped bits d (the result is then in the subnormal range, at its fixed unit):
/// every tie, near-tie and carry pattern of the dropped bits, with the kept bit even and odd.
template <class T>
void addDroppedBitCases(std::vector<Case>& cases) {
    using F = Format<T>;
    for (int d = 1; d <= F::p + 3; ++d) {
        std::vector<U64> significands;
        if (d < F::p) {
            const U64 lo = U64{1} << (F::p - 1 - d);
            const U64 hi = U64{1} << (F::p - d);  // exclusive
            const U64 mask = (U64{1} << d) - 1U;
            const U64 half = U64{1} << (d - 1);
            for (const U64 high : {lo, lo + 1U, (lo + hi) / 2U, (lo + hi) / 2U + 1U, hi - 2U, hi - 1U}) {
                if (high < lo || high >= hi) {
                    continue;
                }
                for (const U64 low : {U64{0}, U64{1}, half - 1U, half, half + 1U, mask}) {
                    significands.push_back((high << d) | (low & mask));
                }
            }
        } else {
            for (const U64 s : {F::hidden, F::hidden + 1U, (F::hidden >> 1U) * 3U, (F::hidden << 1U) - 1U}) {
                significands.push_back(s);
            }
        }
        for (const int exponent : {F::emax, 0, F::emin}) {
            const U64 field = static_cast<U64>(exponent + F::emax);
            const int n = F::emin - exponent - d;
            for (const U64 s : significands) {
                const U64 x = (field << (F::p - 1)) | (s & (F::hidden - 1U));
                cases.push_back({x, n});
                cases.push_back({x | F::signBit, n});
            }
        }
    }
}

/// Every scaling, from below the subnormal range to above the normal one, of subnormal significands.
template <class T>
void addSubnormalInputCases(std::vector<Case>& cases) {
    using F = Format<T>;
    const U64 quarter = F::hidden >> 1U;
    for (const U64 m : {U64{1}, U64{2}, U64{3}, U64{4}, U64{5}, quarter - 1U, quarter, quarter + 1U, F::hidden - 1U}) {
        for (int n = -(F::p + 3); n <= F::emax - F::emin + F::p + 3; ++n) {
            cases.push_back({m, n});
            cases.push_back({m | F::signBit, n});
        }
    }
}

/// Seeded random cases: half uniform in bits and scale, half with a scale that puts the result near
/// the subnormal range.
template <class T>
void addRandomCases(std::vector<Case>& cases, std::size_t count) {
    using F = Format<T>;
    arnsf_test::DeterministicRng rng(0xFA5U);
    const int span = 2 * (F::emax - F::emin) + 4 * F::p;
    while (cases.size() < count) {
        const U64 x = rng.nextU64() & F::widthMask;
        const U64 field = (x >> (F::p - 1)) & F::fieldMax;
        if (field == F::fieldMax) {
            continue;  // infinity or NaN
        }
        int n = 0;
        if ((rng.nextU64() & 1U) == 0U) {
            n = static_cast<int>(rng.uniformInt(static_cast<U64>(span) + 1U)) - span / 2;
        } else {
            const int exponent = field == 0U ? F::emin : static_cast<int>(field) - F::emax;
            n = F::emin - exponent - 2 + static_cast<int>(rng.uniformInt(static_cast<U64>(F::p) + 5U));
        }
        cases.push_back({x, n});
    }
}

}  // namespace

TEMPLATE_TEST_CASE("FA5: subnormal numbers are not flushed to zero and not treated as zero", "[geometry][fa5]", float,
                   double) {
    using T = TestType;
    using F = Format<T>;
    const T least = opaque(std::numeric_limits<T>::denorm_min());
    const T three = opaque(T{3});
    // A flushed product would be 0; a subnormal operand treated as zero would also give 0.
    REQUIRE(bitsOf<T>(least * three) == 3U);
    REQUIRE(bitsOf<T>(opaque(std::numeric_limits<T>::min()) / opaque(T{2})) == (F::hidden >> 1U));
    REQUIRE(least != T{0});
    REQUIRE(std::fegetround() == FE_TONEAREST);
#if defined(ARNSF_TEST_HAS_MXCSR)
    // MXCSR bit 15 is flush-to-zero, bit 6 is denormals-are-zero.
    REQUIRE((_mm_getcsr() & 0x8040U) == 0U);
#endif
}

TEMPLATE_TEST_CASE("FA5: scalbn into the subnormal range, hand-computed cases", "[geometry][fa5]", float, double) {
    using T = TestType;
    using F = Format<T>;
    const T least = std::numeric_limits<T>::denorm_min();  // the unit 2^(emin−p+1)
    const auto scaled = [](T x, int n) { return bitsOf<T>(std::scalbn(opaque(x), opaque(n))); };
    // Ties to even, in units of `least`: 1/2 → 0, 3/2 → 2, 5/2 → 2, 7/2 → 4; below half → 0; above half → 1.
    REQUIRE(scaled(least, -1) == 0U);
    REQUIRE(scaled(-least, -1) == F::signBit);  // −0 keeps the sign
    REQUIRE(scaled(T{3} * least, -1) == 2U);
    REQUIRE(scaled(T{5} * least, -1) == 2U);
    REQUIRE(scaled(T{7} * least, -1) == 4U);
    REQUIRE(scaled(least, -2) == 0U);
    REQUIRE(scaled(T{2} * least, -2) == 0U);  // exactly 1/2 → 0
    REQUIRE(scaled(T{3} * least, -2) == 1U);  // 3/4 → 1
    REQUIRE(scaled(T{5} * least, -2) == 1U);  // 5/4 → 1
    REQUIRE(scaled(T{6} * least, -2) == 2U);  // 3/2 → 2
    REQUIRE(scaled(-T{3} * least, -2) == (F::signBit | 1U));
    // A tie into the smallest normal number: (2^p − 1) units halved is 2^(p−1) − 1/2 units, whose
    // kept bit is odd, so it rounds up to 2^(p−1) units = the smallest normal number.
    const U64 allOnes = (F::hidden << 1U) - 1U;          // 2^p − 1
    const T tieInput = static_cast<T>(allOnes) * least;  // exact: p bits
    REQUIRE(scaled(tieInput, -1) == F::hidden);
    REQUIRE(fromBits<T>(F::hidden) == std::numeric_limits<T>::min());
    REQUIRE(scaled(-tieInput, -1) == (F::signBit | F::hidden));
    // A tie between two subnormal numbers: (2^p − 3)/2 units lies half-way between 2^(p−1) − 2 and
    // 2^(p−1) − 1 units, and the even one, 2^(p−1) − 2, is chosen.
    REQUIRE(scaled(static_cast<T>(allOnes - 2U) * least, -1) == F::hidden - 2U);
    // Exact results and exact halves.
    REQUIRE(scaled(least, -F::emin + F::p - 1) == bitsOf<T>(T{1}));  // a subnormal scaled into the normal range
    REQUIRE(scaled(T{1}, F::emin - F::p + 1) == 1U);
    REQUIRE(scaled(T{1}, F::emin - F::p) == 0U);  // exactly half a unit: tie to even, 0
    REQUIRE(scaled(T{1}, F::emin - F::p - 1) == 0U);
    REQUIRE(scaled(T{1}, F::emin) == bitsOf<T>(std::numeric_limits<T>::min()));
    REQUIRE(scaled(T{1.5}, F::emin - 1) == (F::hidden >> 1U) + (F::hidden >> 2U));  // exact subnormal
    // Overflow, zero, infinity and NaN.
    REQUIRE(scaled(std::numeric_limits<T>::max(), 1) == bitsOf<T>(std::numeric_limits<T>::infinity()));
    REQUIRE(scaled(-std::numeric_limits<T>::max(), 1) == bitsOf<T>(-std::numeric_limits<T>::infinity()));
    REQUIRE(scaled(T{0}, -1000) == 0U);
    REQUIRE(scaled(-T{0}, 1000) == F::signBit);
    REQUIRE(scaled(std::numeric_limits<T>::infinity(), -1000) == bitsOf<T>(std::numeric_limits<T>::infinity()));
    REQUIRE(std::isnan(std::scalbn(opaque(std::numeric_limits<T>::quiet_NaN()), opaque(-3))));
}

TEMPLATE_TEST_CASE("FA5: scalbn agrees with an exact integer reference", "[geometry][fa5]", float, double) {
    using T = TestType;
    std::vector<Case> cases;
    addDroppedBitCases<T>(cases);
    addSubnormalInputCases<T>(cases);
    addRandomCases<T>(cases, cases.size() + 20000U);

    std::size_t mismatches = 0;
    std::size_t referenceMismatches = 0;
    Case first{0U, 0};
    U64 firstGot = 0;
    U64 firstWant = 0;
    for (const Case& c : cases) {
        const U64 want = expectedScalbn<T>(c.x, c.n);
        const U64 got = bitsOf<T>(std::scalbn(opaque(fromBits<T>(c.x)), opaque(c.n)));
        if (got != want) {
            if (mismatches == 0U) {
                first = c;
                firstGot = got;
                firstWant = want;
            }
            ++mismatches;
        }
        if constexpr (std::is_same_v<T, float>) {
            // The reference itself against the hardware: for a float and |n| ≤ 300 the product with 2ⁿ
            // is exact in double, and one conversion double → float rounds to nearest, ties to even.
            if (c.n >= -300 && c.n <= 300) {
                const double power = fromBits<double>(static_cast<U64>(c.n + 1023) << 52U);
                const float viaDouble = static_cast<float>(static_cast<double>(fromBits<float>(c.x)) * power);
                if (bitsOf<float>(viaDouble) != want) {
                    ++referenceMismatches;
                }
            }
        }
    }
    CAPTURE(first.x, first.n, firstGot, firstWant);
    CHECK(mismatches == 0U);
    CHECK(referenceMismatches == 0U);
    CHECK(cases.size() > 20000U);
}
