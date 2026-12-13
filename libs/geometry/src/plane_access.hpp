// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Read-only access of the compiled procedures to the private factor `k̂` of a `Plane`
/// (TECHNICAL_SPECIFICATION §8.5.5, §8.5.6.5). Private to `arnsf_geometry` and its tests.

#include <arnsf/geometry/plane.hpp>

namespace arnsf::geometry::detail {

struct PlaneAccess {
    template <class T>
    [[nodiscard]] static constexpr T factor(const Plane<T>& plane) noexcept {
        return plane.m_factor;
    }
};

}  // namespace arnsf::geometry::detail
