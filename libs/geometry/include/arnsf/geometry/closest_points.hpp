// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Closest points and distance of two segments (TECHNICAL_SPECIFICATION §8.5.5.2, §8.5.6.13;
/// ADR-034). Compiled into `arnsf_geometry` and explicitly instantiated for `float` and `double`.
/// The line-pair operations are not implemented (ADR-035).

#include <arnsf/geometry/detail/scalar.hpp>
#include <arnsf/geometry/segment.hpp>
#include <arnsf/math/vector3.hpp>

#include <type_traits>

namespace arnsf::geometry {

/// A point on each of two segments and their parameters, `s` of the first and `t` of the second,
/// both in [0, 1] (§8.5.5.2). "First" and "second" are argument positions.
template <class T>
struct ClosestPointPair {
    static_assert(detail::kSupportedScalar<T>, "arnsf::geometry supports float and double only");

    math::Vector3<T> pointOnFirst{};
    math::Vector3<T> pointOnSecond{};
    T s{};
    T t{};
};

using ClosestPointPairf = ClosestPointPair<float>;
using ClosestPointPaird = ClosestPointPair<double>;

static_assert(std::is_aggregate_v<ClosestPointPaird>);
static_assert(std::is_trivially_copyable_v<ClosestPointPaird> && std::is_standard_layout_v<ClosestPointPaird>);

/// The closest-point pair of two closed segments. The pair is classified by test D2 with no angular
/// tolerance; D2 is a numerical classification, not an exact-parallelism test (an exactly parallel
/// pair is always classified as parallel).
///
/// - `non-parallel` (certifies an angle sine σ > 1.1715ε): the unique minimizing pair, in exact
///   arithmetic.
/// - `parallel` (implies σ ≤ 6.8285ε): a representative pair, the midpoint of the overlap. Its
///   distance is at least the minimum D* and exceeds it by at most `2σ‖second.end − second.start‖`
///   in exact arithmetic. It can be positive for segments that touch.
/// - A zero-length segment gets parameter 0.
///
/// Floating-point accuracy of the parameters and points is UNVERIFIED (§8.5.6.12), including the
/// branch taken when a decision value lies within rounding of 0 or 1. Results are finite when every
/// input coordinate has magnitude at most Ω/4 (CONDITIONAL; not asserted); outside that range they
/// are unspecified.
///
/// Preconditions (expensive asserts): `isValid(first)`, `isValid(second)`. With assertions
/// disabled, the result of a violation is unspecified.
template <class T>
[[nodiscard]] ClosestPointPair<T> closestPoints(const Segment<T>& first, const Segment<T>& second);

/// The length of `pointOnFirst − pointOnSecond` of the pair of `closestPoints`, with the scaled norm
/// (§8.5.5.2). Contract, range and preconditions as `closestPoints`; rounding accuracy UNVERIFIED.
template <class T>
[[nodiscard]] T distance(const Segment<T>& first, const Segment<T>& second);

}  // namespace arnsf::geometry
