// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// 4-component column vector (TECHNICAL_SPECIFICATION §8.1, §8.4.1, §8.4.3).
///
/// `Vector4` is an aggregate with public members `x, y, z, w` (in that order) that
/// default to zero, so `Vector4d{1.0, 2.0, 3.0, 4.0}` is valid. It is trivially copyable,
/// standard-layout and unpadded (`sizeof == 4 · sizeof(T)`). There is no
/// `operator[]`, no conversion to or from another vector size and no swizzle
/// (MC-2). No numerical error bound is stated for any operation (accuracy is
/// UNVERIFIED, ADR-035).

#include <arnsf/core/assert.hpp>
#include <arnsf/math/scalar.hpp>

#include <algorithm>
#include <cmath>
#include <concepts>
#include <optional>
#include <type_traits>

namespace arnsf::math {

template <std::floating_point T>
struct Vector4 {
    T x{};
    T y{};
    T z{};
    T w{};

    [[nodiscard]] static constexpr Vector4 zero() noexcept { return {}; }
    [[nodiscard]] static constexpr Vector4 unitX() noexcept { return {T{1}, T{0}, T{0}, T{0}}; }
    [[nodiscard]] static constexpr Vector4 unitY() noexcept { return {T{0}, T{1}, T{0}, T{0}}; }
    [[nodiscard]] static constexpr Vector4 unitZ() noexcept { return {T{0}, T{0}, T{1}, T{0}}; }
    [[nodiscard]] static constexpr Vector4 unitW() noexcept { return {T{0}, T{0}, T{0}, T{1}}; }

    constexpr Vector4& operator+=(const Vector4& other) noexcept {
        x += other.x;
        y += other.y;
        z += other.z;
        w += other.w;
        return *this;
    }
    constexpr Vector4& operator-=(const Vector4& other) noexcept {
        x -= other.x;
        y -= other.y;
        z -= other.z;
        w -= other.w;
        return *this;
    }
    constexpr Vector4& operator*=(T s) noexcept {
        x *= s;
        y *= s;
        z *= s;
        w *= s;
        return *this;
    }
    /// IEEE division; division by zero yields infinities or NaN.
    constexpr Vector4& operator/=(T s) noexcept {
        x /= s;
        y /= s;
        z /= s;
        w /= s;
        return *this;
    }

    /// Exact component-wise IEEE equality (`-0 == +0`; NaN is unequal to everything).
    [[nodiscard]] friend constexpr bool operator==(const Vector4&, const Vector4&) noexcept = default;
};

using Vector4f = Vector4<float>;
using Vector4d = Vector4<double>;

static_assert(std::is_aggregate_v<Vector4d>);
static_assert(std::is_trivially_copyable_v<Vector4d> && std::is_standard_layout_v<Vector4d>);
static_assert(sizeof(Vector4f) == 4 * sizeof(float) && sizeof(Vector4d) == 4 * sizeof(double));

template <std::floating_point T>
[[nodiscard]] constexpr Vector4<T> operator+(const Vector4<T>& a, const Vector4<T>& b) noexcept {
    return {a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w};
}
template <std::floating_point T>
[[nodiscard]] constexpr Vector4<T> operator-(const Vector4<T>& a, const Vector4<T>& b) noexcept {
    return {a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w};
}
template <std::floating_point T>
[[nodiscard]] constexpr Vector4<T> operator-(const Vector4<T>& v) noexcept {
    return {-v.x, -v.y, -v.z, -v.w};
}
template <std::floating_point T>
[[nodiscard]] constexpr Vector4<T> operator*(const Vector4<T>& v, T s) noexcept {
    return {v.x * s, v.y * s, v.z * s, v.w * s};
}
template <std::floating_point T>
[[nodiscard]] constexpr Vector4<T> operator*(T s, const Vector4<T>& v) noexcept {
    return {s * v.x, s * v.y, s * v.z, s * v.w};
}
/// IEEE division; division by zero yields infinities or NaN.
template <std::floating_point T>
[[nodiscard]] constexpr Vector4<T> operator/(const Vector4<T>& v, T s) noexcept {
    return {v.x / s, v.y / s, v.z / s, v.w / s};
}

/// `a.x·b.x + a.y·b.y + a.z·b.z + a.w·b.w`, summed left to right. May overflow or underflow.
template <std::floating_point T>
[[nodiscard]] constexpr T dot(const Vector4<T>& a, const Vector4<T>& b) noexcept {
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

template <std::floating_point T>
[[nodiscard]] constexpr T lengthSquared(const Vector4<T>& v) noexcept {
    return dot(v, v);
}

/// Euclidean length (`√dot(v, v)`; overflows or underflows for extreme components).
template <std::floating_point T>
[[nodiscard]] T length(const Vector4<T>& v) noexcept {
    return std::sqrt(lengthSquared(v));
}

template <std::floating_point T>
[[nodiscard]] bool isFinite(const Vector4<T>& v) noexcept {
    return isFinite(v.x) && isFinite(v.y) && isFinite(v.z) && isFinite(v.w);
}

/// Component-wise `approxEqual` (see scalar.hpp).
template <std::floating_point T>
[[nodiscard]] bool approxEqual(const Vector4<T>& a, const Vector4<T>& b, T absTol, T relTol) noexcept {
    return approxEqual(a.x, b.x, absTol, relTol) &&
           approxEqual(a.y, b.y, absTol, relTol) &&
           approxEqual(a.z, b.z, absTol, relTol) &&
           approxEqual(a.w, b.w, absTol, relTol);
}

namespace detail {
template <std::floating_point T>
[[nodiscard]] T maxAbsComponent(const Vector4<T>& v) noexcept {
    return std::max({std::abs(v.x), std::abs(v.y), std::abs(v.z), std::abs(v.w)});
}
}  // namespace detail

/// Unit vector in the direction of `v`, or `std::nullopt` iff `v` is zero (either
/// sign) or has a non-finite component. Divides by the largest absolute component
/// first, so tiny and huge finite vectors normalize without underflow or overflow.
template <std::floating_point T>
[[nodiscard]] std::optional<Vector4<T>> tryNormalize(const Vector4<T>& v) noexcept {
    if (!isFinite(v)) {
        return std::nullopt;
    }
    const T scale = detail::maxAbsComponent(v);
    if (scale == T{0}) {
        return std::nullopt;
    }
    const Vector4<T> scaled = v / scale;  // Largest component has magnitude 1.
    return scaled / length(scaled);
}

/// As `tryNormalize(v)`, and also `std::nullopt` if `length(v) < minLength`
/// (a length equal to `minLength` succeeds). `minLength` is absolute, in the units
/// of `v`, chosen by the caller; `minLength <= 0` or NaN adds no restriction.
template <std::floating_point T>
[[nodiscard]] std::optional<Vector4<T>> tryNormalize(const Vector4<T>& v, T minLength) noexcept {
    if (!isFinite(v)) {
        return std::nullopt;
    }
    const T scale = detail::maxAbsComponent(v);
    if (scale == T{0}) {
        return std::nullopt;
    }
    const Vector4<T> scaled = v / scale;
    const T scaledLength = length(scaled);
    if (scale * scaledLength < minLength) {
        return std::nullopt;
    }
    return scaled / scaledLength;
}

/// Unit vector in the direction of `v`.
/// Precondition (asserted): `v` is finite and non-zero. With assertions disabled,
/// a zero input yields NaN components.
template <std::floating_point T>
[[nodiscard]] Vector4<T> normalize(const Vector4<T>& v) {
    ARNSF_ASSERT(isFinite(v) && !(v == Vector4<T>::zero()));
    const Vector4<T> scaled = v / detail::maxAbsComponent(v);
    return scaled / length(scaled);
}

}  // namespace arnsf::math
