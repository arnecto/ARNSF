// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Scaling procedure S (TECHNICAL_SPECIFICATION §8.5.6.4) and the vector operations of the
/// compiled procedures. Private to `arnsf_geometry`.
///
/// Everything here has internal linkage on purpose: the inline functions of the math headers can
/// be emitted by a consumer's translation unit with the consumer's floating-point flags, and the
/// linker may then use that copy here too. The operation order is that of §8.4 (`math::dot`,
/// `math::cross`). Not covered by this: the inline `math::tryNormalize` of the normalizing
/// `Plane` factories and of the line of `intersect(Plane, Plane)`, and the inline `isValid` of
/// the triangle assertion.

#include <arnsf/math/vector3.hpp>

#include <cmath>

namespace arnsf::geometry::detail {
namespace {

template <class T>
[[nodiscard]] math::Vector3<T> subtracted(const math::Vector3<T>& a, const math::Vector3<T>& b) noexcept {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

template <class T>
[[nodiscard]] math::Vector3<T> times(const math::Vector3<T>& v, T s) noexcept {
    return {v.x * s, v.y * s, v.z * s};
}

/// `(x₁y₁ + x₂y₂) + x₃y₃`.
template <class T>
[[nodiscard]] T dotProduct(const math::Vector3<T>& a, const math::Vector3<T>& b) noexcept {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

template <class T>
[[nodiscard]] math::Vector3<T> crossProduct(const math::Vector3<T>& a, const math::Vector3<T>& b) noexcept {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

template <class T>
[[nodiscard]] bool allFinite(const math::Vector3<T>& v) noexcept {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

template <class T>
[[nodiscard]] T larger(T a, T b) noexcept {
    return a < b ? b : a;
}

/// The largest absolute component (S1); exact for finite components.
template <class T>
[[nodiscard]] T maxAbs(const math::Vector3<T>& v) noexcept {
    return larger(larger(std::abs(v.x), std::abs(v.y)), std::abs(v.z));
}

/// `v · 2^exponent` (S1, S2).
template <class T>
[[nodiscard]] math::Vector3<T> scaledBy(const math::Vector3<T>& v, int exponent) noexcept {
    return {std::scalbn(v.x, exponent), std::scalbn(v.y, exponent), std::scalbn(v.z, exponent)};
}

/// The exponent `e` of a group with largest magnitude `m` (S1). The zero branch is 0, so
/// `ilogb(0)` is never called; a non-finite `m` (only with assertions disabled) is left alone.
template <class T>
[[nodiscard]] int groupExponent(T m) noexcept {
    return (m == T{0} || !std::isfinite(m)) ? 0 : std::ilogb(m);
}

/// The parameter `t̂` in [0, 1] of a segment from the signed heights of its endpoints, each scaled
/// by its own group exponent (ADR-040): `H₀ ⊘ (H₀ ⊖ H₁)` with both heights rescaled to the larger
/// exponent. The zero tests use the values before rescaling, so it is never 0/0.
/// Precondition: the values are not both strictly positive or both strictly negative.
template <class T>
[[nodiscard]] T segmentParameter(T atStart, int startExponent, T atEnd, int endExponent) noexcept {
    if (atStart == T{0}) {
        return T{0};
    }
    if (atEnd == T{0}) {
        return T{1};
    }
    const int e = startExponent < endExponent ? endExponent : startExponent;
    const T start = std::scalbn(atStart, startExponent - e);
    return start / (start - std::scalbn(atEnd, endExponent - e));
}

/// `origin + direction · t`.
template <class T>
[[nodiscard]] math::Vector3<T> pointAt(const math::Vector3<T>& origin, const math::Vector3<T>& direction,
                                       T t) noexcept {
    const math::Vector3<T> offset = times(direction, t);
    return {origin.x + offset.x, origin.y + offset.y, origin.z + offset.z};
}

/// Norm of a non-unit finite vector (S5): the group v is scaled, the zero branch is 0.
template <class T>
[[nodiscard]] T scaledNorm(const math::Vector3<T>& v) noexcept {
    const T m = maxAbs(v);
    if (m == T{0}) {
        return T{0};
    }
    const int e = std::ilogb(m);
    const math::Vector3<T> s = scaledBy(v, -e);
    return std::scalbn(std::sqrt(dotProduct(s, s)), e);
}

}  // namespace
}  // namespace arnsf::geometry::detail
