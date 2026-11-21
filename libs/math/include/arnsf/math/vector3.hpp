// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// 3-component column vector (TECHNICAL_SPECIFICATION §8.1, §8.4).
///
/// `Vector3` is an aggregate with public members `x, y, z` (in that order) that
/// default to zero, so `Vector3d{1.0, 2.0, 3.0}` is valid. It is trivially
/// copyable, standard-layout and unpadded (`sizeof == 3 · sizeof(T)`).

#include <arnsf/core/assert.hpp>
#include <arnsf/math/scalar.hpp>

#include <algorithm>
#include <cmath>
#include <concepts>
#include <optional>
#include <type_traits>

namespace arnsf::math {

template <std::floating_point T>
struct Vector3 {
    T x{};
    T y{};
    T z{};

    [[nodiscard]] static constexpr Vector3 zero() noexcept { return {}; }
    [[nodiscard]] static constexpr Vector3 unitX() noexcept { return {T{1}, T{0}, T{0}}; }
    [[nodiscard]] static constexpr Vector3 unitY() noexcept { return {T{0}, T{1}, T{0}}; }
    [[nodiscard]] static constexpr Vector3 unitZ() noexcept { return {T{0}, T{0}, T{1}}; }

    constexpr Vector3& operator+=(const Vector3& other) noexcept {
        x += other.x;
        y += other.y;
        z += other.z;
        return *this;
    }
    constexpr Vector3& operator-=(const Vector3& other) noexcept {
        x -= other.x;
        y -= other.y;
        z -= other.z;
        return *this;
    }
    constexpr Vector3& operator*=(T s) noexcept {
        x *= s;
        y *= s;
        z *= s;
        return *this;
    }
    /// IEEE division; division by zero yields infinities or NaN.
    constexpr Vector3& operator/=(T s) noexcept {
        x /= s;
        y /= s;
        z /= s;
        return *this;
    }

    /// Exact component-wise IEEE equality (representation-level comparison).
    [[nodiscard]] friend constexpr bool operator==(const Vector3&, const Vector3&) noexcept = default;
};

using Vector3f = Vector3<float>;
using Vector3d = Vector3<double>;

static_assert(std::is_aggregate_v<Vector3d>);
static_assert(std::is_trivially_copyable_v<Vector3d> && std::is_standard_layout_v<Vector3d>);
static_assert(sizeof(Vector3f) == 3 * sizeof(float) && sizeof(Vector3d) == 3 * sizeof(double));

template <std::floating_point T>
[[nodiscard]] constexpr Vector3<T> operator+(const Vector3<T>& a, const Vector3<T>& b) noexcept {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
template <std::floating_point T>
[[nodiscard]] constexpr Vector3<T> operator-(const Vector3<T>& a, const Vector3<T>& b) noexcept {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
template <std::floating_point T>
[[nodiscard]] constexpr Vector3<T> operator-(const Vector3<T>& v) noexcept {
    return {-v.x, -v.y, -v.z};
}
template <std::floating_point T>
[[nodiscard]] constexpr Vector3<T> operator*(const Vector3<T>& v, T s) noexcept {
    return {v.x * s, v.y * s, v.z * s};
}
template <std::floating_point T>
[[nodiscard]] constexpr Vector3<T> operator*(T s, const Vector3<T>& v) noexcept {
    return {s * v.x, s * v.y, s * v.z};
}
/// IEEE division; division by zero yields infinities or NaN.
template <std::floating_point T>
[[nodiscard]] constexpr Vector3<T> operator/(const Vector3<T>& v, T s) noexcept {
    return {v.x / s, v.y / s, v.z / s};
}

template <std::floating_point T>
[[nodiscard]] constexpr T dot(const Vector3<T>& a, const Vector3<T>& b) noexcept {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

/// Right-handed cross product.
template <std::floating_point T>
[[nodiscard]] constexpr Vector3<T> cross(const Vector3<T>& a, const Vector3<T>& b) noexcept {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

template <std::floating_point T>
[[nodiscard]] constexpr T lengthSquared(const Vector3<T>& v) noexcept {
    return dot(v, v);
}

/// Euclidean length (`√dot(v, v)`; may overflow for components near the type's limit).
template <std::floating_point T>
[[nodiscard]] T length(const Vector3<T>& v) noexcept {
    return std::sqrt(lengthSquared(v));
}

template <std::floating_point T>
[[nodiscard]] bool isFinite(const Vector3<T>& v) noexcept {
    return isFinite(v.x) && isFinite(v.y) && isFinite(v.z);
}

/// Component-wise `approxEqual` (see scalar.hpp).
template <std::floating_point T>
[[nodiscard]] bool approxEqual(const Vector3<T>& a, const Vector3<T>& b, T absTol, T relTol) noexcept {
    return approxEqual(a.x, b.x, absTol, relTol) && approxEqual(a.y, b.y, absTol, relTol) &&
           approxEqual(a.z, b.z, absTol, relTol);
}

namespace detail {
template <std::floating_point T>
[[nodiscard]] T maxAbsComponent(const Vector3<T>& v) noexcept {
    return std::max({std::abs(v.x), std::abs(v.y), std::abs(v.z)});
}
}  // namespace detail

/// Unit vector in the direction of `v`, or `std::nullopt` iff `v` is zero or has a
/// non-finite component. Scales by the largest absolute component first, so tiny
/// and huge finite vectors normalize without underflow or overflow.
template <std::floating_point T>
[[nodiscard]] std::optional<Vector3<T>> tryNormalize(const Vector3<T>& v) noexcept {
    if (!isFinite(v)) {
        return std::nullopt;
    }
    const T scale = detail::maxAbsComponent(v);
    if (scale == T{0}) {
        return std::nullopt;
    }
    const Vector3<T> scaled = v / scale;  // Largest component has magnitude 1.
    return scaled / length(scaled);
}

/// As `tryNormalize(v)`, and also `std::nullopt` if `length(v) < minLength`.
/// `minLength` is absolute, in the units of `v`, chosen by the caller.
template <std::floating_point T>
[[nodiscard]] std::optional<Vector3<T>> tryNormalize(const Vector3<T>& v, T minLength) noexcept {
    if (!isFinite(v)) {
        return std::nullopt;
    }
    const T scale = detail::maxAbsComponent(v);
    if (scale == T{0}) {
        return std::nullopt;
    }
    const Vector3<T> scaled = v / scale;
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
[[nodiscard]] Vector3<T> normalize(const Vector3<T>& v) {
    ARNSF_ASSERT(isFinite(v) && !(v == Vector3<T>::zero()));
    const Vector3<T> scaled = v / detail::maxAbsComponent(v);
    return scaled / length(scaled);
}

}  // namespace arnsf::math
