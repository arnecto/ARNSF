// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Result of the closest-point queries of `Line`, `Ray` and `Segment`
/// (TECHNICAL_SPECIFICATION §8.5.5.1).

#include <arnsf/geometry/detail/scalar.hpp>
#include <arnsf/math/vector3.hpp>

#include <type_traits>

namespace arnsf::geometry {

/// A point on a line, ray or segment and its parameter `t` (§8.5.4): a signed length along the
/// unit direction of a `Line` or `Ray`, a fraction in [0, 1] of a `Segment`.
template <class T>
struct PointOnLine {
    static_assert(detail::kSupportedScalar<T>, "arnsf::geometry supports float and double only");

    math::Vector3<T> point{};
    T t{};
};

using PointOnLinef = PointOnLine<float>;
using PointOnLined = PointOnLine<double>;

static_assert(std::is_aggregate_v<PointOnLined>);
static_assert(std::is_trivially_copyable_v<PointOnLined> && std::is_standard_layout_v<PointOnLined>);

}  // namespace arnsf::geometry
