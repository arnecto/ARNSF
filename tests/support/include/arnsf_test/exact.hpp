// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Exact arithmetic test oracle (G-7: "where exact arithmetic is required, use an
/// independent test oracle").
///
/// Every finite binary32/binary64 value is a dyadic rational m·2^e. Sums,
/// differences, products and quotients of such values are rationals, so they are
/// represented here exactly as an unreduced fraction of arbitrary-precision
/// integers. Comparisons are exact (cross-multiplication, no division). Square
/// roots are not rational; `sqrtLowerBound` / `sqrtUpperBound` give rigorous
/// rational bounds instead.
///
/// The oracle shares no code with the library under test and performs no
/// floating-point arithmetic after the exact conversion of its inputs.
/// It is a test utility: correctness and clarity over speed; it allocates.

#include <compare>
#include <cstdint>
#include <string>
#include <vector>

namespace arnsf_test {

/// Arbitrary-precision signed integer (sign-magnitude, 32-bit limbs).
class BigInt {
public:
    BigInt() = default;
    BigInt(std::int64_t value);  // NOLINT(google-explicit-constructor): integer literals are natural here.

    [[nodiscard]] static BigInt fromUnsigned(std::uint64_t value);
    /// 2^k for k ≥ 0.
    [[nodiscard]] static BigInt pow2(int k);

    [[nodiscard]] int sign() const { return m_negative ? -1 : (m_limbs.empty() ? 0 : 1); }
    [[nodiscard]] bool isZero() const { return m_limbs.empty(); }
    /// Number of significant bits of |*this| (0 for zero).
    [[nodiscard]] int bitLength() const;
    [[nodiscard]] BigInt abs() const;
    /// Decimal representation, e.g. "-123".
    [[nodiscard]] std::string toString() const;

    /// |*this| · 2^k for k ≥ 0 (sign kept).
    [[nodiscard]] BigInt shiftedLeft(int k) const;
    /// Truncation of |*this| / 2^k for k ≥ 0 (sign kept unless the result is zero).
    [[nodiscard]] BigInt shiftedRight(int k) const;

    friend BigInt operator+(const BigInt& a, const BigInt& b);
    friend BigInt operator-(const BigInt& a, const BigInt& b);
    friend BigInt operator*(const BigInt& a, const BigInt& b);
    friend BigInt operator-(const BigInt& a);
    friend bool operator==(const BigInt& a, const BigInt& b);
    friend std::strong_ordering operator<=>(const BigInt& a, const BigInt& b);

private:
    std::vector<std::uint32_t> m_limbs;  // Little-endian magnitude, no leading zero limbs.
    bool m_negative = false;             // Never true for zero.

    void normalize();
};

/// floor(sqrt(n)) for n ≥ 0.
[[nodiscard]] BigInt isqrt(const BigInt& n);

/// Exact rational number num/den with den > 0 (kept unreduced).
class Rational {
public:
    Rational() = default;
    Rational(std::int64_t value);  // NOLINT(google-explicit-constructor)
    explicit Rational(const BigInt& integer);
    Rational(const BigInt& num, const BigInt& den);

    [[nodiscard]] const BigInt& num() const { return m_num; }
    [[nodiscard]] const BigInt& den() const { return m_den; }
    [[nodiscard]] int sign() const { return m_num.sign(); }
    [[nodiscard]] bool isZero() const { return m_num.isZero(); }
    [[nodiscard]] Rational abs() const;
    /// *this · 2^k for any integer k.
    [[nodiscard]] Rational timesPow2(int k) const;
    /// "num/den" in decimal (unreduced).
    [[nodiscard]] std::string toString() const;

    friend Rational operator+(const Rational& a, const Rational& b);
    friend Rational operator-(const Rational& a, const Rational& b);
    friend Rational operator*(const Rational& a, const Rational& b);
    /// Precondition: b ≠ 0.
    friend Rational operator/(const Rational& a, const Rational& b);
    friend Rational operator-(const Rational& a);
    friend bool operator==(const Rational& a, const Rational& b);
    friend std::strong_ordering operator<=>(const Rational& a, const Rational& b);

private:
    BigInt m_num{0};
    BigInt m_den{1};
};

/// Exact value of a finite double. Precondition: `std::isfinite(x)`.
[[nodiscard]] Rational exact(double x);
/// Exact value of a finite float. Precondition: `std::isfinite(x)`.
[[nodiscard]] Rational exact(float x);

/// Rigorous bounds on sqrt(q) for q = n/d ≥ 0 (d = den(q) > 0), bits ≥ 0.
/// With r = isqrt(n·d·4^bits): lower = r / (d·2^bits), and upper = lower when
/// r² = n·d·4^bits, otherwise (r + 1) / (d·2^bits). Hence
/// lower ≤ sqrt(q) ≤ upper and upper − lower ≤ 1 / (d·2^bits).
[[nodiscard]] Rational sqrtLowerBound(const Rational& q, int bits);
[[nodiscard]] Rational sqrtUpperBound(const Rational& q, int bits);

}  // namespace arnsf_test
