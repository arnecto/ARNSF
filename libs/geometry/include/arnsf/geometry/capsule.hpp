// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Closed solid set of points within `radius` of `segment` (TECHNICAL_SPECIFICATION §8.5.4,
/// §8.5.5.6). Axis, length and end caps are derived from the segment.
///
/// A `Capsule` has finite segment endpoints and a finite `radius ≥ 0` by construction; a
/// zero-length segment (a sphere), `radius == 0` (the segment) and both (a point) are valid.

#include <arnsf/core/assert.hpp>
#include <arnsf/geometry/detail/ball.hpp>
#include <arnsf/geometry/detail/rigid.hpp>
#include <arnsf/geometry/detail/scalar.hpp>
#include <arnsf/geometry/segment.hpp>
#include <arnsf/math/quaternion.hpp>
#include <arnsf/math/scalar.hpp>
#include <arnsf/math/transform.hpp>
#include <arnsf/math/vector3.hpp>

#include <algorithm>
#include <optional>
#include <type_traits>

namespace arnsf::geometry {

template <class T>
class Capsule {
    static_assert(detail::kSupportedScalar<T>, "arnsf::geometry supports float and double only");

public:
    /// Zero-length segment at the frame origin, radius 0.
    constexpr Capsule() noexcept = default;

    /// `nullopt` if an endpoint or the radius is non-finite or the radius is negative.
    [[nodiscard]] static std::optional<Capsule> tryFromSegmentRadius(const Segment<T>& segment, T radius) noexcept {
        if (!isValid(segment) || !math::isFinite(radius) || !(radius >= T{0})) {
            return std::nullopt;
        }
        return Capsule{segment, radius};
    }

    [[nodiscard]] constexpr Segment<T> segment() const noexcept { return m_segment; }
    [[nodiscard]] constexpr T radius() const noexcept { return m_radius; }

    /// Exact member-wise IEEE equality, not geometric equivalence.
    [[nodiscard]] friend constexpr bool operator==(const Capsule&, const Capsule&) noexcept = default;

private:
    constexpr Capsule(const Segment<T>& segment, T radius) noexcept : m_segment(segment), m_radius(radius) {}

    Segment<T> m_segment{};
    T m_radius{};
};

using Capsulef = Capsule<float>;
using Capsuled = Capsule<double>;

static_assert(!std::is_aggregate_v<Capsuled>);
static_assert(std::is_trivially_copyable_v<Capsuled> && std::is_standard_layout_v<Capsuled>);

/// Always `true`: a `Capsule` is valid by construction.
template <class T>
[[nodiscard]] constexpr bool isValid(const Capsule<T>& /*capsule*/) noexcept {
    return true;
}

/// The capsule `inB` expressed in frame A (§8.5.5.6); the radius is unchanged. The rotation is
/// renormalized, so the identity need not return a bitwise equal capsule. Numerical accuracy:
/// UNVERIFIED.
///
/// Preconditions (asserted): finite translation and `isUnit` rotation; endpoint and translation
/// components at most `B_T = 2^(emax − p)` in magnitude. With assertions disabled, a violation
/// that makes the result invalid returns the default capsule.
template <class T>
[[nodiscard]] Capsule<T> transformed(const math::Transform<T>& t_ab, const Capsule<T>& inB) {
    ARNSF_ASSERT(detail::isValidTransform(t_ab));
    ARNSF_ASSERT(detail::isWithinMagnitude(t_ab.translation));
    ARNSF_ASSERT(detail::isWithinMagnitude(inB.segment().start) && detail::isWithinMagnitude(inB.segment().end));
    const math::Quaternion<T> qHat = math::normalize(t_ab.rotation);
    const Segment<T> segment{detail::transformedPoint(qHat, t_ab.translation, inB.segment().start),
                             detail::transformedPoint(qHat, t_ab.translation, inB.segment().end)};
    const std::optional<Capsule<T>> result = Capsule<T>::tryFromSegmentRadius(segment, inB.radius());
    return result ? *result : Capsule<T>{};
}

// Point queries (§8.5.5.1–§8.5.5.3). They refer to the closed solid, as the ball of
// radius `radius` around the closest point of the central segment. Numerical accuracy and
// representable range: UNVERIFIED; "true if and only if" describes the mathematical contract,
// which the floating-point result may miss near the surface, for degenerate shapes and for
// extreme magnitudes; intermediate overflow or underflow can make a result non-finite or wrong.
//
// Preconditions (expensive asserts): `p` and `tolerance` are finite. With assertions disabled,
// the result of a violation is unspecified.

/// `p` itself if it is inside; otherwise the point of the surface towards `p`.
template <class T>
[[nodiscard]] math::Vector3<T> closestPoint(const Capsule<T>& capsule, const math::Vector3<T>& p) {
    ARNSF_ASSERT_EXPENSIVE(math::isFinite(p));
    return detail::closestPointOfBall(detail::closestPointOfSegment(capsule.segment(), p).point, capsule.radius(), p);
}

/// Negative inside, zero on the surface, positive outside.
template <class T>
[[nodiscard]] T signedDistance(const Capsule<T>& capsule, const math::Vector3<T>& p) {
    ARNSF_ASSERT_EXPENSIVE(math::isFinite(p));
    return detail::signedDistanceToBall(detail::closestPointOfSegment(capsule.segment(), p).point, capsule.radius(), p);
}

/// Distance to the solid: `max(signedDistance(capsule, p), 0)`.
template <class T>
[[nodiscard]] T distance(const Capsule<T>& capsule, const math::Vector3<T>& p) {
    return std::max(signedDistance(capsule, p), T{0});
}

/// Whether `p` belongs to the closed solid, evaluated with zero tolerance on squared lengths.
template <class T>
[[nodiscard]] bool contains(const Capsule<T>& capsule, const math::Vector3<T>& p) {
    ARNSF_ASSERT_EXPENSIVE(math::isFinite(p));
    return detail::isInBall(detail::closestPointOfSegment(capsule.segment(), p).point, capsule.radius(), p);
}

/// `signedDistance(capsule, p) ≤ tolerance` (inclusive). The tolerance is an absolute length; a
/// negative one shrinks the set.
template <class T>
[[nodiscard]] bool contains(const Capsule<T>& capsule, const math::Vector3<T>& p, T tolerance) {
    ARNSF_ASSERT_EXPENSIVE(math::isFinite(tolerance));
    return signedDistance(capsule, p) <= tolerance;
}

}  // namespace arnsf::geometry
