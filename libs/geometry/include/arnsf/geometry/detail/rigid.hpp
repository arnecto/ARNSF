// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Shared preconditions and point mapping of `transformed` (TECHNICAL_SPECIFICATION §8.5.5.6).

#include <arnsf/geometry/detail/scalar.hpp>
#include <arnsf/math/quaternion.hpp>
#include <arnsf/math/transform.hpp>
#include <arnsf/math/vector3.hpp>

#include <cmath>
#include <limits>

namespace arnsf::geometry::detail {

/// `2^exponent` for `exponent ≥ 0`, exact while it is representable.
template <class T>
[[nodiscard]] constexpr T powerOfTwo(int exponent) noexcept {
    T result{1};
    for (int i = 0; i < exponent; ++i) {
        result *= T{2};
    }
    return result;
}

/// `B_T = 2^(emax − p)` (§8.5.6.3): 2^970 for `double`, 2^103 for `float`.
template <class T>
inline constexpr T kMaxInputMagnitude =
    powerOfTwo<T>(std::numeric_limits<T>::max_exponent - 1 - std::numeric_limits<T>::digits);

/// Every component is at most `B_T` in magnitude (false for NaN and infinities).
template <class T>
[[nodiscard]] bool isWithinMagnitude(const math::Vector3<T>& v) noexcept {
    return std::abs(v.x) <= kMaxInputMagnitude<T> && std::abs(v.y) <= kMaxInputMagnitude<T> &&
           std::abs(v.z) <= kMaxInputMagnitude<T>;
}

/// Precondition of `transformed` on the transform: finite translation, `isUnit` rotation.
template <class T>
[[nodiscard]] bool isValidTransform(const math::Transform<T>& transform) noexcept {
    return math::isFinite(transform.translation) && math::isUnit(transform.rotation);
}

/// `rotate(qHat, p) + translation`, with `qHat` the normalized rotation of the transform.
template <class T>
[[nodiscard]] math::Vector3<T> transformedPoint(const math::Quaternion<T>& qHat, const math::Vector3<T>& translation,
                                                const math::Vector3<T>& p) {
    return math::rotate(qHat, p) + translation;
}

}  // namespace arnsf::geometry::detail
