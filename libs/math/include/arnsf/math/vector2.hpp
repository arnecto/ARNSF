// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// 2-component column vector (TECHNICAL_SPECIFICATION §8.1, §8.4.1, §8.4.2).
///
/// `Vector2` is an aggregate with public members `x, y` (in that order) that
/// default to zero, so `Vector2d{1.0, 2.0}` is valid. It is trivially copyable,
/// standard-layout and unpadded (`sizeof == 2 · sizeof(T)`). There is no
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
struct Vector2 {
    T x{};
    T y{};

    [[nodiscard]] static constexpr Vector2 zero() noexcept { return {}; }
    [[nodiscard]] static constexpr Vector2 unitX() noexcept { return {T{1}, T{0}}; }
    [[nodiscard]] static constexpr Vector2 unitY() noexcept { return {T{0}, T{1}}; }

    constexpr Vector2& operator+=(const Vector2& other) noexcept {
        x += other.x;
        y += other.y;
        return *this;
    }
    constexpr Vector2& operator-=(const Vector2& other) noexcept {
        x -= other.x;
        y -= other.y;
        return *this;
    }
    constexpr Vector2& operator*=(T s) noexcept {
        x *= s;
        y *= s;
        return *this;
    }
    /// IEEE division; division by zero yields infinities or NaN.
    constexpr Vector2& operator/=(T s) noexcept {
        x /= s;
        y /= s;
        return *this;
    }

    /// Exact component-wise IEEE equality (`-0 == +0`; NaN is unequal to everything).
    [[nodiscard]] friend constexpr bool operator==(const Vector2&, const Vector2&) noexcept = default;
};

using Vector2f = Vector2<float>;
using Vector2d = Vector2<double>;

static_assert(std::is_aggregate_v<Vector2d>);
static_assert(std::is_trivially_copyable_v<Vector2d> && std::is_standard_layout_v<Vector2d>);
static_assert(sizeof(Vector2f) == 2 * sizeof(float) && sizeof(Vector2d) == 2 * sizeof(double));

template <std::floating_point T>
[[nodiscard]] constexpr Vector2<T> operator+(const Vector2<T>& a, const Vector2<T>& b) noexcept {
    return {a.x + b.x, a.y + b.y};
}
template <std::floating_point T>
[[nodiscard]] constexpr Vector2<T> operator-(const Vector2<T>& a, const Vector2<T>& b) noexcept {
    return {a.x - b.x, a.y - b.y};
}
template <std::floating_point T>
[[nodiscard]] constexpr Vector2<T> operator-(const Vector2<T>& v) noexcept {
    return {-v.x, -v.y};
}
template <std::floating_point T>
[[nodiscard]] constexpr Vector2<T> operator*(const Vector2<T>& v, T s) noexcept {
    return {v.x * s, v.y * s};
}
template <std::floating_point T>
[[nodiscard]] constexpr Vector2<T> operator*(T s, const Vector2<T>& v) noexcept {
    return {s * v.x, s * v.y};
}
/// IEEE division; division by zero yields infinities or NaN.
template <std::floating_point T>
[[nodiscard]] constexpr Vector2<T> operator/(const Vector2<T>& v, T s) noexcept {
    return {v.x / s, v.y / s};
}

/// `a.x·b.x + a.y·b.y`, summed left to right. May overflow or underflow.
template <std::floating_point T>
[[nodiscard]] constexpr T dot(const Vector2<T>& a, const Vector2<T>& b) noexcept {
    return a.x * b.x + a.y * b.y;
}

/// Scalar cross product `a.x·b.y − a.y·b.x`: the z component of the 3D cross
/// product. Positive when `b` is counter-clockwise from `a` (MC-1; there is no
/// separate `perpDot`). May cancel for nearly parallel inputs; its sign is not
/// certified.
template <std::floating_point T>
[[nodiscard]] constexpr T cross(const Vector2<T>& a, const Vector2<T>& b) noexcept {
    return a.x * b.y - a.y * b.x;
}

template <std::floating_point T>
[[nodiscard]] constexpr T lengthSquared(const Vector2<T>& v) noexcept {
    return dot(v, v);
}

/// Euclidean length (`√dot(v, v)`; overflows or underflows for extreme components).
template <std::floating_point T>
[[nodiscard]] T length(const Vector2<T>& v) noexcept {
    return std::sqrt(lengthSquared(v));
}

template <std::floating_point T>
[[nodiscard]] bool isFinite(const Vector2<T>& v) noexcept {
    return isFinite(v.x) && isFinite(v.y);
}

/// Component-wise `approxEqual` (see scalar.hpp).
template <std::floating_point T>
[[nodiscard]] bool approxEqual(const Vector2<T>& a, const Vector2<T>& b, T absTol, T relTol) noexcept {
    return approxEqual(a.x, b.x, absTol, relTol) &&
           approxEqual(a.y, b.y, absTol, relTol);
}

namespace detail {
template <std::floating_point T>
[[nodiscard]] T maxAbsComponent(const Vector2<T>& v) noexcept {
    return std::max({std::abs(v.x), std::abs(v.y)});
}
}  // namespace detail

/// Unit vector in the direction of `v`, or `std::nullopt` iff `v` is zero (either
/// sign) or has a non-finite component. Divides by the largest absolute component
/// first, so tiny and huge finite vectors normalize without underflow or overflow.
template <std::floating_point T>
[[nodiscard]] std::optional<Vector2<T>> tryNormalize(const Vector2<T>& v) noexcept {
    if (!isFinite(v)) {
        return std::nullopt;
    }
    const T scale = detail::maxAbsComponent(v);
    if (scale == T{0}) {
        return std::nullopt;
    }
    const Vector2<T> scaled = v / scale;  // Largest component has magnitude 1.
    return scaled / length(scaled);
}

/// As `tryNormalize(v)`, and also `std::nullopt` if `length(v) < minLength`
/// (a length equal to `minLength` succeeds). `minLength` is absolute, in the units
/// of `v`, chosen by the caller; `minLength <= 0` or NaN adds no restriction.
template <std::floating_point T>
[[nodiscard]] std::optional<Vector2<T>> tryNormalize(const Vector2<T>& v, T minLength) noexcept {
    if (!isFinite(v)) {
        return std::nullopt;
    }
    const T scale = detail::maxAbsComponent(v);
    if (scale == T{0}) {
        return std::nullopt;
    }
    const Vector2<T> scaled = v / scale;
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
[[nodiscard]] Vector2<T> normalize(const Vector2<T>& v) {
    ARNSF_ASSERT(isFinite(v) && !(v == Vector2<T>::zero()));
    const Vector2<T> scaled = v / detail::maxAbsComponent(v);
    return scaled / length(scaled);
}

}  // namespace arnsf::math
