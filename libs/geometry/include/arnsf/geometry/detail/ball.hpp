// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Point queries of a solid ball, shared by `Sphere` and `Capsule` (the ball around the closest
/// point of its segment) (TECHNICAL_SPECIFICATION §8.5.5.1–§8.5.5.3).

#include <arnsf/geometry/detail/scalar.hpp>
#include <arnsf/math/vector3.hpp>

#include <cmath>

namespace arnsf::geometry::detail {

/// Zero-tolerance containment, in squared form.
template <class T>
[[nodiscard]] bool isInBall(const math::Vector3<T>& center, T radius, const math::Vector3<T>& p) noexcept {
    return math::lengthSquared(p - center) <= radius * radius;
}

/// `p` itself if it is in the ball by `isInBall`; otherwise the surface point towards `p`.
template <class T>
[[nodiscard]] math::Vector3<T> closestPointOfBall(const math::Vector3<T>& center, T radius,
                                                  const math::Vector3<T>& p) noexcept {
    if (isInBall(center, radius, p)) {
        return p;
    }
    const math::Vector3<T> offset = p - center;
    return center + offset * (radius / math::length(offset));
}

template <class T>
[[nodiscard]] T signedDistanceToBall(const math::Vector3<T>& center, T radius, const math::Vector3<T>& p) noexcept {
    return math::length(p - center) - radius;
}

}  // namespace arnsf::geometry::detail
