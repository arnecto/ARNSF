// SPDX-License-Identifier: Apache-2.0
//
// Validation of the exact arithmetic test oracle (arnsf_test/exact.hpp).
//
// Independence: reference values are either known constants (powers of two,
// factorials, the binary value of 0.1) or follow from theorems of IEEE 754
// arithmetic that do not involve the oracle — the error-free transformations
// TwoSum (Knuth) and TwoProduct (Dekker/Veltkamp). These hold for round-to-
// nearest binary arithmetic without FP contraction, which ARNSF builds
// guarantee (TECHNICAL_SPECIFICATION §10.9; test_fp_contraction.cpp).

#include <arnsf_test/exact.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstdint>
#include <limits>
#include <string>

using arnsf_test::BigInt;
using arnsf_test::exact;
using arnsf_test::Rational;

namespace {

// Random integer in [-2^30, 2^30), so sums and products fit in int64.
std::int64_t smallInt(arnsf_test::DeterministicRng& rng) {
    return static_cast<std::int64_t>(rng.uniformInt(std::uint64_t{1} << 31U)) - (std::int64_t{1} << 30);
}

// Random finite double with exponent in [minExp, maxExp] and a random sign.
double randomDouble(arnsf_test::DeterministicRng& rng, int minExp, int maxExp) {
    const double mantissa = 1.0 + rng.uniform01();  // [1, 2)
    const int span = maxExp - minExp + 1;
    const int e = minExp + static_cast<int>(rng.uniformInt(static_cast<std::uint64_t>(span)));
    const double value = std::ldexp(mantissa, e);
    return (rng.nextU64() & 1U) != 0U ? -value : value;
}

// Knuth TwoSum: a + b == s + e exactly (round-to-nearest, no overflow).
void twoSum(double a, double b, double& s, double& e) {
    s = a + b;
    const double bb = s - a;
    e = (a - (s - bb)) + (b - bb);
}

// Veltkamp split for binary64: a == hi + lo, each with at most 26 significant bits.
void split(double a, double& hi, double& lo) {
    constexpr double factor = 134217729.0;  // 2^27 + 1
    const double c = factor * a;
    hi = c - (c - a);
    lo = a - hi;
}

// Dekker TwoProduct: a·b == p + e exactly (no overflow, no underflow).
void twoProduct(double a, double b, double& p, double& e) {
    p = a * b;
    double ah = 0.0;
    double al = 0.0;
    double bh = 0.0;
    double bl = 0.0;
    split(a, ah, al);
    split(b, bh, bl);
    e = ((ah * bh - p) + ah * bl + al * bh) + al * bl;
}

}  // namespace

TEST_CASE("BigInt: agrees with int64 arithmetic on small operands", "[exact][bigint]") {
    arnsf_test::DeterministicRng rng(20261123U);
    for (int i = 0; i < 2000; ++i) {
        const std::int64_t a = smallInt(rng);
        const std::int64_t b = smallInt(rng);
        REQUIRE(BigInt(a) + BigInt(b) == BigInt(a + b));
        REQUIRE(BigInt(a) - BigInt(b) == BigInt(a - b));
        REQUIRE(BigInt(a) * BigInt(b) == BigInt(a * b));
        REQUIRE((BigInt(a) < BigInt(b)) == (a < b));
        REQUIRE((BigInt(a) == BigInt(b)) == (a == b));
        REQUIRE(BigInt(a).toString() == std::to_string(a));
    }
}

TEST_CASE("BigInt: large values, shifts and decimal output", "[exact][bigint]") {
    REQUIRE(BigInt::pow2(128).toString() == "340282366920938463463374607431768211456");
    REQUIRE(BigInt(std::numeric_limits<std::int64_t>::min()).toString() == "-9223372036854775808");
    REQUIRE(BigInt::fromUnsigned(std::numeric_limits<std::uint64_t>::max()).toString() == "18446744073709551615");
    REQUIRE(BigInt(1000000000).toString() == "1000000000");

    BigInt factorial(1);
    for (std::int64_t k = 2; k <= 30; ++k) {
        factorial = factorial * BigInt(k);
    }
    REQUIRE(factorial.toString() == "265252859812191058636308480000000");

    // (2^100 + 1)(2^100 − 1) = 2^200 − 1
    const BigInt p100 = BigInt::pow2(100);
    REQUIRE((p100 + BigInt(1)) * (p100 - BigInt(1)) == BigInt::pow2(200) - BigInt(1));
    REQUIRE(BigInt::pow2(200).bitLength() == 201);
    REQUIRE(BigInt::pow2(200).shiftedRight(150) == BigInt::pow2(50));
    REQUIRE(BigInt(-12).shiftedLeft(70).shiftedRight(70) == BigInt(-12));
    REQUIRE(BigInt(7).shiftedRight(3).isZero());
    REQUIRE((-BigInt(0)).sign() == 0);
}

TEST_CASE("isqrt: floor square root", "[exact][bigint]") {
    REQUIRE(isqrt(BigInt(0)).isZero());
    REQUIRE(isqrt(BigInt(1)) == BigInt(1));
    REQUIRE(isqrt(BigInt(15)) == BigInt(3));
    REQUIRE(isqrt(BigInt(16)) == BigInt(4));
    const BigInt tenTo20 = BigInt(10000000000) * BigInt(10000000000);
    REQUIRE(isqrt(tenTo20 * tenTo20) == tenTo20);

    arnsf_test::DeterministicRng rng(77U);
    for (int i = 0; i < 300; ++i) {
        // Random multi-limb value: product of random 64-bit values, plus a random offset.
        const BigInt n = BigInt::fromUnsigned(rng.nextU64()) * BigInt::fromUnsigned(rng.nextU64()) *
                             BigInt::fromUnsigned(rng.nextU64() | 1U) +
                         BigInt::fromUnsigned(rng.nextU64());
        const BigInt r = isqrt(n);
        REQUIRE(r * r <= n);
        REQUIRE((r + BigInt(1)) * (r + BigInt(1)) > n);
    }
}

TEST_CASE("exact(): binary values of floating-point numbers", "[exact]") {
    // 0.1 == 3602879701896397 · 2^-55 in binary64 and 13421773 · 2^-27 in binary32.
    REQUIRE(exact(0.1) == Rational(BigInt(3602879701896397), BigInt::pow2(55)));
    REQUIRE(exact(0.1F) == Rational(BigInt(13421773), BigInt::pow2(27)));
    REQUIRE(exact(-0.0).isZero());
    REQUIRE(exact(0.0F).isZero());
    REQUIRE(exact(1.5) == Rational(3) / Rational(2));
    REQUIRE(exact(-3.0) == Rational(-3));
    REQUIRE(exact(std::numeric_limits<double>::denorm_min()) == Rational(1).timesPow2(-1074));
    REQUIRE(exact(std::numeric_limits<double>::min()) == Rational(1).timesPow2(-1022));
    REQUIRE(exact(std::numeric_limits<double>::max()) == Rational(BigInt::pow2(53) - BigInt(1)).timesPow2(1024 - 53));
    REQUIRE(exact(std::numeric_limits<float>::denorm_min()) == Rational(1).timesPow2(-149));
    REQUIRE(exact(std::numeric_limits<float>::max()) == Rational(BigInt::pow2(24) - BigInt(1)).timesPow2(128 - 24));
    REQUIRE(exact(std::numeric_limits<double>::epsilon()) == Rational(1).timesPow2(-52));
}

TEST_CASE("Rational: field operations and exact ordering", "[exact]") {
    const Rational third = Rational(1) / Rational(3);
    REQUIRE(third * Rational(3) == Rational(1));
    REQUIRE(third < Rational(1) / Rational(2));
    REQUIRE(-third < Rational(0));
    REQUIRE(Rational(BigInt(1), BigInt(-3)) == -third);  // Negative denominator is normalized.
    REQUIRE(Rational(1) / -third == Rational(-3));
    REQUIRE((third - third).isZero());
    REQUIRE((-third).abs() == third);
    REQUIRE(Rational(5).timesPow2(-3) == Rational(5) / Rational(8));
    REQUIRE(Rational(6) / Rational(4) == Rational(3) / Rational(2));  // Equality of unreduced forms.
    // 0.1 + 0.2 != 0.3 in binary64, and the oracle sees the exact difference.
    REQUIRE(exact(0.1) + exact(0.2) != exact(0.3));
    REQUIRE(exact(0.1 + 0.2) - (exact(0.1) + exact(0.2)) == Rational(1).timesPow2(-55));
}

TEST_CASE("Rational: TwoSum identity a + b == s + e (binary64)", "[exact]") {
    arnsf_test::DeterministicRng rng(1001U);
    for (int i = 0; i < 3000; ++i) {
        const double a = randomDouble(rng, -60, 60);
        const double b = randomDouble(rng, -60, 60);
        double s = 0.0;
        double e = 0.0;
        twoSum(a, b, s, e);
        REQUIRE(exact(a) + exact(b) == exact(s) + exact(e));
    }
    // Subnormal range: addition of subnormals is exact, so e == 0.
    double s = 0.0;
    double e = 0.0;
    twoSum(3.0 * std::numeric_limits<double>::denorm_min(), std::numeric_limits<double>::denorm_min(), s, e);
    REQUIRE(e == 0.0);
    REQUIRE(exact(s) == Rational(4).timesPow2(-1074));
}

TEST_CASE("Rational: TwoProduct identity a * b == p + e (binary64)", "[exact]") {
    arnsf_test::DeterministicRng rng(2002U);
    for (int i = 0; i < 3000; ++i) {
        const double a = randomDouble(rng, -200, 200);
        const double b = randomDouble(rng, -200, 200);
        double p = 0.0;
        double e = 0.0;
        twoProduct(a, b, p, e);
        REQUIRE(exact(a) * exact(b) == exact(p) + exact(e));
    }
}

TEST_CASE("Rational: one rounding of a product is within half an ulp", "[exact]") {
    // |fl(a*b) − a*b| ≤ u·|a*b| for normal results (u = 2^-53).
    arnsf_test::DeterministicRng rng(3003U);
    const Rational u = Rational(1).timesPow2(-53);
    for (int i = 0; i < 2000; ++i) {
        const double a = randomDouble(rng, -100, 100);
        const double b = randomDouble(rng, -100, 100);
        const Rational product = exact(a) * exact(b);
        const Rational error = (exact(a * b) - product).abs();
        REQUIRE(error <= u * product.abs());
    }
}

TEST_CASE("sqrt bounds: rigorous and tight", "[exact]") {
    // Perfect squares give equal bounds.
    const Rational nineQuarters = Rational(9) / Rational(4);
    REQUIRE(arnsf_test::sqrtLowerBound(nineQuarters, 10) == Rational(3) / Rational(2));
    REQUIRE(arnsf_test::sqrtUpperBound(nineQuarters, 10) == Rational(3) / Rational(2));
    REQUIRE(arnsf_test::sqrtUpperBound(Rational(0), 5).isZero());

    arnsf_test::DeterministicRng rng(4004U);
    for (int i = 0; i < 300; ++i) {
        const Rational q = exact(std::fabs(randomDouble(rng, -300, 300)));
        const int bits = 64;
        const Rational lower = arnsf_test::sqrtLowerBound(q, bits);
        const Rational upper = arnsf_test::sqrtUpperBound(q, bits);
        REQUIRE(lower * lower <= q);
        REQUIRE(upper * upper >= q);
        REQUIRE(upper - lower <= Rational(1) / Rational(q.den().shiftedLeft(bits), BigInt(1)));
    }
    // sqrt(2) lies in [1.41421356, 1.41421357].
    REQUIRE(arnsf_test::sqrtLowerBound(Rational(2), 40) >= Rational(141421356) / Rational(100000000));
    REQUIRE(arnsf_test::sqrtUpperBound(Rational(2), 40) <= Rational(141421357) / Rational(100000000));
}
