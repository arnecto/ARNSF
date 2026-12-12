// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Closed segment `{start + t·(end − start) : t ∈ [0, 1]}` (TECHNICAL_SPECIFICATION §8.5.4,
/// §8.5.5.6).
///
/// `Segment` is an aggregate with public members `start, end` (in that order); finiteness is a
/// precondition of the operations, checkable with `isValid`. `start == end` is a valid point.

#include <arnsf/core/assert.hpp>
#include <arnsf/geometry/detail/rigid.hpp>
#include <arnsf/geometry/detail/scalar.hpp>
#include <arnsf/math/quaternion.hpp>
#include <arnsf/math/transform.hpp>
#include <arnsf/math/vector3.hpp>

#include <type_traits>

namespace arnsf::geometry {

template <class T>
struct Segment {
    static_assert(detail::kSupportedScalar<T>, "arnsf::geometry supports float and double only");

    math::Vector3<T> start{};
    math::Vector3<T> end{};

    /// Exact member-wise IEEE equality, not geometric equivalence.
    [[nodiscard]] friend constexpr bool operator==(const Segment&, const Segment&) noexcept = default;
};

using Segmentf = Segment<float>;
using Segmentd = Segment<double>;

static_assert(std::is_aggregate_v<Segmentd>);
static_assert(std::is_trivially_copyable_v<Segmentd> && std::is_standard_layout_v<Segmentd>);

/// All coordinates finite.
template <class T>
[[nodiscard]] bool isValid(const Segment<T>& segment) noexcept {
    return math::isFinite(segment.start) && math::isFinite(segment.end);
}

/// The segment `inB` expressed in frame A (§8.5.5.6). The rotation is renormalized, so the
/// identity need not return a bitwise equal segment. Numerical accuracy: UNVERIFIED.
///
/// Preconditions (asserted): finite translation and `isUnit` rotation; `isValid(inB)`; point and
/// translation components at most `B_T = 2^(emax − p)` in magnitude. With assertions disabled,
/// the result of a violation is unspecified.
template <class T>
[[nodiscard]] Segment<T> transformed(const math::Transform<T>& t_ab, const Segment<T>& inB) {
    ARNSF_ASSERT(detail::isValidTransform(t_ab));
    ARNSF_ASSERT(detail::isWithinMagnitude(t_ab.translation));
    ARNSF_ASSERT(isValid(inB));
    ARNSF_ASSERT(detail::isWithinMagnitude(inB.start) && detail::isWithinMagnitude(inB.end));
    const math::Quaternion<T> qHat = math::normalize(t_ab.rotation);
    return {detail::transformedPoint(qHat, t_ab.translation, inB.start),
            detail::transformedPoint(qHat, t_ab.translation, inB.end)};
}

}  // namespace arnsf::geometry
