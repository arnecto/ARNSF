// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// The steps MS, QC and CQ of the segment-pair procedure (TECHNICAL_SPECIFICATION §8.5.6.13) and
/// test D2 (§8.5.6.5). Private to `arnsf_geometry` and its tests.

#include "scaling.hpp"

#include <cmath>
#include <limits>

namespace arnsf::geometry::detail {
namespace {

/// `S = 2^exponent · value`.
template <class T>
struct Scaled {
    T value{};
    int exponent = 0;
};

/// MS(x, p, y, q): `2^p·x + 2^q·y` as `2^m·N`, each term scaled by its own magnitude.
/// Precondition: `x` and `y` finite.
template <class T>
[[nodiscard]] Scaled<T> mixedSum(T x, int p, T y, int q) noexcept {
    if (x == T{0} && y == T{0}) {
        return {T{0}, 0};
    }
    if (x == T{0}) {
        const int e = std::ilogb(y);
        return {std::scalbn(y, -e), q + e};
    }
    if (y == T{0}) {
        const int e = std::ilogb(x);
        return {std::scalbn(x, -e), p + e};
    }
    const int ex = p + std::ilogb(x);
    const int ey = q + std::ilogb(y);
    const int m = ex < ey ? ey : ex;
    return {std::scalbn(x, p - m) + std::scalbn(y, q - m), m};
}

/// The classification of `x = 2^k·n/d`: below 0, above 1, or a value.
template <class T>
struct Quotient {
    enum class Kind { Below, Value, Above };

    Kind kind = Kind::Value;
    T value{};  ///< Meaningful for `Value` only.
};

/// QC(n, d, k). Preconditions: `n` finite, `d` positive and normal. The value is never `−0`.
template <class T>
[[nodiscard]] Quotient<T> classifyQuotient(T n, T d, int k) noexcept {
    using Kind = typename Quotient<T>::Kind;
    if (n < T{0}) {
        return {Kind::Below, T{0}};
    }
    if (n == T{0}) {
        return {Kind::Value, T{0}};
    }
    const int jn = std::ilogb(n);
    const int jd = std::ilogb(d);
    const T ratio = std::scalbn(n, -jn) / std::scalbn(d, -jd);
    const int e = jn - jd + k;
    if (e >= 1) {
        return {Kind::Above, T{1}};
    }
    if (e <= -1) {
        return {Kind::Value, std::scalbn(ratio, e)};
    }
    if (ratio > T{1}) {
        return {Kind::Above, T{1}};
    }
    return {Kind::Value, ratio};
}

/// CQ(n, d, k): QC clamped to [0, 1].
template <class T>
[[nodiscard]] T clampedQuotient(T n, T d, int k) noexcept {
    const Quotient<T> q = classifyQuotient(n, d, k);
    if (q.kind == Quotient<T>::Kind::Below) {
        return T{0};
    }
    if (q.kind == Quotient<T>::Kind::Above) {
        return T{1};
    }
    return q.value;
}

/// The cross product of D2 and its scaled norm.
template <class T>
struct PairTest {
    math::Vector3<T> cross{};
    T crossNorm{};
    bool parallel = false;
};

/// D2 with `τa = 0` for two nonzero segment directions, each scaled by its own group exponent:
/// parallel if `fl‖u × v‖ ≤ 4ε ⊗ N̂(u) ⊗ N̂(v)`.
template <class T>
[[nodiscard]] PairTest<T> testSegmentPair(const math::Vector3<T>& u, const math::Vector3<T>& v) noexcept {
    const math::Vector3<T> cross = crossProduct(u, v);
    const T crossNorm = scaledNorm(cross);
    const T threshold = (T{4} * std::numeric_limits<T>::epsilon()) * scaledNorm(u) * scaledNorm(v);
    return {cross, crossNorm, crossNorm <= threshold};
}

}  // namespace
}  // namespace arnsf::geometry::detail
