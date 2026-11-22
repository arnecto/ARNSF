// SPDX-License-Identifier: Apache-2.0
//
// Exact arithmetic test oracle (see arnsf_test/exact.hpp). Integer-only after the
// exact conversion of the floating-point inputs.

#include <arnsf_test/exact.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <utility>

namespace arnsf_test {

namespace {

using Limbs = std::vector<std::uint32_t>;

void trim(Limbs& a) {
    while (!a.empty() && a.back() == 0U) {
        a.pop_back();
    }
}

int compareMagnitude(const Limbs& a, const Limbs& b) {
    if (a.size() != b.size()) {
        return a.size() < b.size() ? -1 : 1;
    }
    for (std::size_t i = a.size(); i-- > 0;) {
        if (a[i] != b[i]) {
            return a[i] < b[i] ? -1 : 1;
        }
    }
    return 0;
}

Limbs addMagnitude(const Limbs& a, const Limbs& b) {
    const Limbs& longer = a.size() >= b.size() ? a : b;
    const Limbs& shorter = a.size() >= b.size() ? b : a;
    Limbs out(longer.size() + 1U, 0U);
    std::uint64_t carry = 0U;
    for (std::size_t i = 0; i < longer.size(); ++i) {
        const std::uint64_t sum = std::uint64_t{longer[i]} + (i < shorter.size() ? shorter[i] : 0U) + carry;
        out[i] = static_cast<std::uint32_t>(sum);
        carry = sum >> 32U;
    }
    out[longer.size()] = static_cast<std::uint32_t>(carry);
    trim(out);
    return out;
}

// Precondition: |a| ≥ |b|.
Limbs subtractMagnitude(const Limbs& a, const Limbs& b) {
    Limbs out(a.size(), 0U);
    std::int64_t borrow = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        std::int64_t diff = std::int64_t{a[i]} - (i < b.size() ? std::int64_t{b[i]} : 0) - borrow;
        borrow = diff < 0 ? 1 : 0;
        if (diff < 0) {
            diff += std::int64_t{1} << 32;
        }
        out[i] = static_cast<std::uint32_t>(diff);
    }
    trim(out);
    return out;
}

Limbs multiplyMagnitude(const Limbs& a, const Limbs& b) {
    if (a.empty() || b.empty()) {
        return {};
    }
    Limbs out(a.size() + b.size(), 0U);
    for (std::size_t i = 0; i < a.size(); ++i) {
        std::uint64_t carry = 0U;
        for (std::size_t j = 0; j < b.size(); ++j) {
            const std::uint64_t cur = std::uint64_t{a[i]} * b[j] + out[i + j] + carry;
            out[i + j] = static_cast<std::uint32_t>(cur);
            carry = cur >> 32U;
        }
        std::size_t k = i + b.size();
        while (carry != 0U) {
            const std::uint64_t cur = std::uint64_t{out[k]} + carry;
            out[k] = static_cast<std::uint32_t>(cur);
            carry = cur >> 32U;
            ++k;
        }
    }
    trim(out);
    return out;
}

// Divides the magnitude in place by a small divisor and returns the remainder.
std::uint32_t divideMagnitudeSmall(Limbs& a, std::uint32_t divisor) {
    std::uint64_t remainder = 0U;
    for (std::size_t i = a.size(); i-- > 0;) {
        const std::uint64_t cur = (remainder << 32U) | a[i];
        a[i] = static_cast<std::uint32_t>(cur / divisor);
        remainder = cur % divisor;
    }
    trim(a);
    return static_cast<std::uint32_t>(remainder);
}

[[noreturn]] void oracleFailure() {
    // A misuse of the test oracle (precondition violation) aborts the test run.
    std::abort();
}

}  // namespace

// ---- BigInt ----------------------------------------------------------------

BigInt::BigInt(std::int64_t value) {
    // Magnitude via unsigned arithmetic, valid also for INT64_MIN.
    const std::uint64_t magnitude =
        value < 0 ? std::uint64_t{0} - static_cast<std::uint64_t>(value) : static_cast<std::uint64_t>(value);
    *this = fromUnsigned(magnitude);
    m_negative = value < 0;
}

BigInt BigInt::fromUnsigned(std::uint64_t value) {
    BigInt out;
    if (value != 0U) {
        out.m_limbs.push_back(static_cast<std::uint32_t>(value));
        out.m_limbs.push_back(static_cast<std::uint32_t>(value >> 32U));
    }
    out.normalize();
    return out;
}

BigInt BigInt::pow2(int k) {
    if (k < 0) {
        oracleFailure();
    }
    return BigInt(1).shiftedLeft(k);
}

void BigInt::normalize() {
    trim(m_limbs);
    if (m_limbs.empty()) {
        m_negative = false;
    }
}

int BigInt::bitLength() const {
    if (m_limbs.empty()) {
        return 0;
    }
    int bits = static_cast<int>(m_limbs.size() - 1U) * 32;
    std::uint32_t top = m_limbs.back();
    while (top != 0U) {
        ++bits;
        top >>= 1U;
    }
    return bits;
}

BigInt BigInt::abs() const {
    BigInt out = *this;
    out.m_negative = false;
    return out;
}

std::string BigInt::toString() const {
    if (m_limbs.empty()) {
        return "0";
    }
    Limbs magnitude = m_limbs;
    std::string digits;
    while (!magnitude.empty()) {
        std::uint32_t chunk = divideMagnitudeSmall(magnitude, 1000000000U);
        for (int i = 0; i < 9; ++i) {
            digits.push_back(static_cast<char>('0' + chunk % 10U));
            chunk /= 10U;
            if (magnitude.empty() && chunk == 0U) {
                break;
            }
        }
    }
    while (digits.size() > 1U && digits.back() == '0') {
        digits.pop_back();
    }
    if (m_negative) {
        digits.push_back('-');
    }
    std::reverse(digits.begin(), digits.end());
    return digits;
}

BigInt BigInt::shiftedLeft(int k) const {
    if (k < 0) {
        oracleFailure();
    }
    if (m_limbs.empty()) {
        return *this;
    }
    const auto limbShift = static_cast<std::size_t>(k / 32);
    const auto bitShift = static_cast<unsigned>(k % 32);
    BigInt out;
    out.m_limbs.assign(m_limbs.size() + limbShift + 1U, 0U);
    for (std::size_t i = 0; i < m_limbs.size(); ++i) {
        const std::uint64_t cur = std::uint64_t{m_limbs[i]} << bitShift;
        out.m_limbs[i + limbShift] |= static_cast<std::uint32_t>(cur);
        out.m_limbs[i + limbShift + 1U] |= static_cast<std::uint32_t>(cur >> 32U);
    }
    out.m_negative = m_negative;
    out.normalize();
    return out;
}

BigInt BigInt::shiftedRight(int k) const {
    if (k < 0) {
        oracleFailure();
    }
    const auto limbShift = static_cast<std::size_t>(k / 32);
    const auto bitShift = static_cast<unsigned>(k % 32);
    if (limbShift >= m_limbs.size()) {
        return {};
    }
    BigInt out;
    out.m_limbs.assign(m_limbs.size() - limbShift, 0U);
    for (std::size_t i = 0; i < out.m_limbs.size(); ++i) {
        std::uint64_t cur = m_limbs[i + limbShift];
        if (i + limbShift + 1U < m_limbs.size()) {
            cur |= std::uint64_t{m_limbs[i + limbShift + 1U]} << 32U;
        }
        out.m_limbs[i] = static_cast<std::uint32_t>(cur >> bitShift);
    }
    out.m_negative = m_negative;
    out.normalize();
    return out;
}

BigInt operator+(const BigInt& a, const BigInt& b) {
    BigInt out;
    if (a.m_negative == b.m_negative) {
        out.m_limbs = addMagnitude(a.m_limbs, b.m_limbs);
        out.m_negative = a.m_negative;
    } else if (compareMagnitude(a.m_limbs, b.m_limbs) >= 0) {
        out.m_limbs = subtractMagnitude(a.m_limbs, b.m_limbs);
        out.m_negative = a.m_negative;
    } else {
        out.m_limbs = subtractMagnitude(b.m_limbs, a.m_limbs);
        out.m_negative = b.m_negative;
    }
    out.normalize();
    return out;
}

BigInt operator-(const BigInt& a) {
    BigInt out = a;
    out.m_negative = !a.m_negative;
    out.normalize();
    return out;
}

BigInt operator-(const BigInt& a, const BigInt& b) {
    return a + (-b);
}

BigInt operator*(const BigInt& a, const BigInt& b) {
    BigInt out;
    out.m_limbs = multiplyMagnitude(a.m_limbs, b.m_limbs);
    out.m_negative = a.m_negative != b.m_negative;
    out.normalize();
    return out;
}

bool operator==(const BigInt& a, const BigInt& b) {
    return a.m_negative == b.m_negative && a.m_limbs == b.m_limbs;
}

std::strong_ordering operator<=>(const BigInt& a, const BigInt& b) {
    if (a.m_negative != b.m_negative) {
        return a.m_negative ? std::strong_ordering::less : std::strong_ordering::greater;
    }
    const int magnitude = compareMagnitude(a.m_limbs, b.m_limbs);
    const int signedOrder = a.m_negative ? -magnitude : magnitude;
    return signedOrder < 0 ? std::strong_ordering::less
                           : (signedOrder > 0 ? std::strong_ordering::greater : std::strong_ordering::equal);
}

BigInt isqrt(const BigInt& n) {
    if (n.sign() < 0) {
        oracleFailure();
    }
    if (n.isZero()) {
        return {};
    }
    // Digit-by-digit (base 4) method: only additions, subtractions, comparisons, shifts.
    BigInt remainder = n;
    BigInt result;
    int shift = (n.bitLength() - 1) & ~1;  // Highest even exponent with 4^(shift/2) ≤ n.
    BigInt bit = BigInt::pow2(shift);
    while (!bit.isZero()) {
        const BigInt trial = result + bit;
        if (remainder >= trial) {
            remainder = remainder - trial;
            result = result.shiftedRight(1) + bit;
        } else {
            result = result.shiftedRight(1);
        }
        bit = bit.shiftedRight(2);
    }
    return result;
}

// ---- Rational --------------------------------------------------------------

Rational::Rational(std::int64_t value) : m_num(value), m_den(1) {}

Rational::Rational(const BigInt& integer) : m_num(integer), m_den(1) {}

Rational::Rational(const BigInt& num, const BigInt& den) : m_num(num), m_den(den) {
    if (den.isZero()) {
        oracleFailure();
    }
    if (den.sign() < 0) {
        m_num = -m_num;
        m_den = -m_den;
    }
}

Rational Rational::abs() const {
    return {m_num.abs(), m_den};
}

Rational Rational::timesPow2(int k) const {
    if (k >= 0) {
        return {m_num.shiftedLeft(k), m_den};
    }
    return {m_num, m_den.shiftedLeft(-k)};
}

std::string Rational::toString() const {
    return m_num.toString() + "/" + m_den.toString();
}

Rational operator+(const Rational& a, const Rational& b) {
    return {a.m_num * b.m_den + b.m_num * a.m_den, a.m_den * b.m_den};
}

Rational operator-(const Rational& a) {
    return {-a.m_num, a.m_den};
}

Rational operator-(const Rational& a, const Rational& b) {
    return a + (-b);
}

Rational operator*(const Rational& a, const Rational& b) {
    return {a.m_num * b.m_num, a.m_den * b.m_den};
}

Rational operator/(const Rational& a, const Rational& b) {
    // The constructor normalizes the sign of the denominator and rejects b = 0.
    return {a.m_num * b.m_den, a.m_den * b.m_num};
}

bool operator==(const Rational& a, const Rational& b) {
    return a.m_num * b.m_den == b.m_num * a.m_den;
}

std::strong_ordering operator<=>(const Rational& a, const Rational& b) {
    // Denominators are positive, so cross-multiplication preserves the order.
    return a.m_num * b.m_den <=> b.m_num * a.m_den;
}

Rational exact(double x) {
    if (!std::isfinite(x)) {
        oracleFailure();
    }
    if (x == 0.0) {
        return {};
    }
    int exponent = 0;
    const double mantissa = std::frexp(x, &exponent);  // |mantissa| in [0.5, 1); exact.
    // 53 significant bits always suffice (subnormals have fewer); the scaling is exact.
    const auto integer = static_cast<std::int64_t>(std::ldexp(mantissa, 53));
    return Rational(integer).timesPow2(exponent - 53);
}

Rational exact(float x) {
    // float -> double is exact for every finite float.
    return exact(static_cast<double>(x));
}

Rational sqrtLowerBound(const Rational& q, int bits) {
    if (q.sign() < 0 || bits < 0) {
        oracleFailure();
    }
    const BigInt scaled = (q.num() * q.den()).shiftedLeft(2 * bits);
    const BigInt root = isqrt(scaled);
    return {root, q.den().shiftedLeft(bits)};
}

Rational sqrtUpperBound(const Rational& q, int bits) {
    if (q.sign() < 0 || bits < 0) {
        oracleFailure();
    }
    const BigInt scaled = (q.num() * q.den()).shiftedLeft(2 * bits);
    const BigInt root = isqrt(scaled);
    const BigInt upper = root * root == scaled ? root : root + BigInt(1);
    return {upper, q.den().shiftedLeft(bits)};
}

}  // namespace arnsf_test
