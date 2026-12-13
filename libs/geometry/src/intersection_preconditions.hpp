// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Precondition of `IntersectionTolerances` (TECHNICAL_SPECIFICATION §8.5.6.2, P1), shared by the
/// compiled intersections. Private to `arnsf_geometry`.

#include <arnsf/geometry/intersection.hpp>

#include <arnsf/core/assert.hpp>

#include <limits>

namespace arnsf::geometry::detail {
namespace {

template <class T>
void assertValidTolerances(const IntersectionTolerances<T>& tolerances) {
    ARNSF_ASSERT(tolerances.angular >= T{0} && tolerances.angular <= T(0.5));
    ARNSF_ASSERT(tolerances.degeneracy >= T{0} && tolerances.degeneracy <= T{1});
    ARNSF_ASSERT(tolerances.distance >= T{0} && tolerances.distance <= std::numeric_limits<T>::max());
}

}  // namespace
}  // namespace arnsf::geometry::detail
