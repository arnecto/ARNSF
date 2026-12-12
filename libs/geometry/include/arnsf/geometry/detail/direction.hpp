// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Direction between two points, for the `tryFromPoints` factories of `Line` and `Ray`
/// (TECHNICAL_SPECIFICATION §8.5.4).

#include <arnsf/geometry/detail/scalar.hpp>
#include <arnsf/math/vector3.hpp>

#include <optional>

namespace arnsf::geometry::detail {

/// Unit vector from `a` towards `b`; `nullopt` if `a == b` or an input is non-finite.
/// A difference of finite points can overflow; the halved points are then subtracted, which
/// gives the same direction.
template <class T>
[[nodiscard]] std::optional<math::Vector3<T>> tryDirectionBetween(const math::Vector3<T>& a,
                                                                  const math::Vector3<T>& b) noexcept {
    if (!math::isFinite(a) || !math::isFinite(b)) {
        return std::nullopt;
    }
    math::Vector3<T> difference = b - a;
    if (!math::isFinite(difference)) {
        difference = b * T(0.5) - a * T(0.5);
    }
    return math::tryNormalize(difference);
}

}  // namespace arnsf::geometry::detail
