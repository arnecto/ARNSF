// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Closed solid oriented box (TECHNICAL_SPECIFICATION §8.5.4, §8.5.5.6).
///
/// `pose` is the box-to-reference transform `T_RB`: it places the box center at
/// `pose.translation` with edges along the rotated axes. The set is
/// `{translation + R(q̄)·x : |x_i| ≤ halfExtents_i}`, where `R(q̄)` is the rotation of the
/// normalized stored quaternion; the stored quaternion need not be exactly unit and is never
/// renormalized implicitly.
///
/// A `Box` has a finite translation, a finite `isUnit` rotation and finite `halfExtents ≥ 0` by
/// construction; zero extents are valid (a rectangle, segment or point). An axis-aligned box has
/// the identity rotation.

#include <arnsf/core/assert.hpp>
#include <arnsf/geometry/detail/rigid.hpp>
#include <arnsf/geometry/detail/scalar.hpp>
#include <arnsf/math/quaternion.hpp>
#include <arnsf/math/transform.hpp>
#include <arnsf/math/vector3.hpp>

#include <algorithm>
#include <cmath>
#include <optional>
#include <type_traits>

namespace arnsf::geometry {

template <class T>
class Box {
    static_assert(detail::kSupportedScalar<T>, "arnsf::geometry supports float and double only");

public:
    /// Identity pose, zero half-extents.
    constexpr Box() noexcept = default;

    /// `nullopt` if the translation, the rotation or a half-extent is non-finite, the rotation
    /// fails `isUnit` (validated, not normalized) or a half-extent is negative.
    [[nodiscard]] static std::optional<Box> tryFromPoseHalfExtents(const math::Transform<T>& pose,
                                                                   const math::Vector3<T>& halfExtents) noexcept {
        if (!math::isFinite(pose.translation) || !math::isFinite(pose.rotation) || !math::isUnit(pose.rotation) ||
            !math::isFinite(halfExtents) ||
            !(halfExtents.x >= T{0} && halfExtents.y >= T{0} && halfExtents.z >= T{0})) {
            return std::nullopt;
        }
        return Box{pose, halfExtents};
    }

    [[nodiscard]] constexpr math::Transform<T> pose() const noexcept { return m_pose; }
    [[nodiscard]] constexpr math::Vector3<T> halfExtents() const noexcept { return m_halfExtents; }

    /// Exact member-wise IEEE equality, not geometric equivalence.
    [[nodiscard]] friend constexpr bool operator==(const Box&, const Box&) noexcept = default;

private:
    constexpr Box(const math::Transform<T>& pose, const math::Vector3<T>& halfExtents) noexcept
        : m_pose(pose), m_halfExtents(halfExtents) {}

    math::Transform<T> m_pose{};
    math::Vector3<T> m_halfExtents{};
};

using Boxf = Box<float>;
using Boxd = Box<double>;

static_assert(!std::is_aggregate_v<Boxd>);
static_assert(std::is_trivially_copyable_v<Boxd> && std::is_standard_layout_v<Boxd>);

/// Always `true`: a `Box` is valid by construction.
template <class T>
[[nodiscard]] constexpr bool isValid(const Box<T>& /*box*/) noexcept {
    return true;
}

/// The box `inB` expressed in frame A (§8.5.5.6): the center is transformed as a point, the
/// rotation becomes `normalize(q̂ * pose.rotation)`, the half-extents are unchanged. The
/// identity need not return a bitwise equal box. Numerical accuracy: UNVERIFIED.
///
/// Preconditions (asserted): finite translation and `isUnit` rotation; center and translation
/// components at most `B_T = 2^(emax − p)` in magnitude. With assertions disabled, a violation
/// that makes the result invalid returns the default box.
template <class T>
[[nodiscard]] Box<T> transformed(const math::Transform<T>& t_ab, const Box<T>& inB) {
    ARNSF_ASSERT(detail::isValidTransform(t_ab));
    ARNSF_ASSERT(detail::isWithinMagnitude(t_ab.translation));
    ARNSF_ASSERT(detail::isWithinMagnitude(inB.pose().translation));
    const math::Quaternion<T> qHat = math::normalize(t_ab.rotation);
    const math::Transform<T> pose{math::normalize(qHat * inB.pose().rotation),
                                  detail::transformedPoint(qHat, t_ab.translation, inB.pose().translation)};
    const std::optional<Box<T>> result = Box<T>::tryFromPoseHalfExtents(pose, inB.halfExtents());
    return result ? *result : Box<T>{};
}

namespace detail {
/// A point in the box frame, with `qHat` the normalized rotation of the box (§8.5.4).
template <class T>
struct BoxLocalPoint {
    math::Quaternion<T> qHat;
    math::Vector3<T> local;
};

template <class T>
[[nodiscard]] BoxLocalPoint<T> toBoxFrame(const Box<T>& box, const math::Vector3<T>& p) {
    const math::Transform<T> pose = box.pose();
    const math::Quaternion<T> qHat = math::normalize(pose.rotation);
    return {qHat, math::rotate(math::conjugate(qHat), p - pose.translation)};
}

/// Zero-tolerance containment of a point given in the box frame (false for NaN coordinates).
template <class T>
[[nodiscard]] bool isInHalfExtents(const math::Vector3<T>& local, const math::Vector3<T>& h) noexcept {
    return std::abs(local.x) <= h.x && std::abs(local.y) <= h.y && std::abs(local.z) <= h.z;
}

/// `value` clamped to [−h, h]; a NaN stays NaN.
template <class T>
[[nodiscard]] T clampToHalfExtent(T value, T h) noexcept {
    if (value < -h) {
        return -h;
    }
    return value > h ? h : value;
}

/// Euclidean signed distance to the box `|x_i| ≤ h_i`: the length of the positive part of
/// `|local| − h` outside, the largest component of `|local| − h` inside.
template <class T>
[[nodiscard]] T signedDistanceToHalfExtents(const math::Vector3<T>& local, const math::Vector3<T>& h) noexcept {
    const math::Vector3<T> excess{std::abs(local.x) - h.x, std::abs(local.y) - h.y, std::abs(local.z) - h.z};
    // Written so that a NaN component (after overflow) is not replaced by zero.
    const math::Vector3<T> outside{excess.x < T{0} ? T{0} : excess.x, excess.y < T{0} ? T{0} : excess.y,
                                   excess.z < T{0} ? T{0} : excess.z};
    T largest = excess.x;
    if (excess.y > largest) {
        largest = excess.y;
    }
    if (excess.z > largest) {
        largest = excess.z;
    }
    return math::length(outside) + (largest < T{0} ? largest : T{0});
}
}  // namespace detail

// Point queries (§8.5.5.1–§8.5.5.3). They refer to the closed solid and all use the same
// box-frame coordinates. Numerical accuracy and representable range: UNVERIFIED; "true if and
// only if" describes the mathematical contract, which the floating-point result may miss near
// the surface, for zero half-extents and for extreme magnitudes; intermediate overflow or
// underflow can make a result non-finite or wrong.
//
// Preconditions (expensive asserts): `p` and `tolerance` are finite. With assertions disabled,
// the result of a violation is unspecified.

/// `p` itself, unchanged, if every box-frame coordinate is within the half-extents; otherwise
/// the clamped point mapped back to the reference frame.
template <class T>
[[nodiscard]] math::Vector3<T> closestPoint(const Box<T>& box, const math::Vector3<T>& p) {
    ARNSF_ASSERT_EXPENSIVE(math::isFinite(p));
    const detail::BoxLocalPoint<T> query = detail::toBoxFrame(box, p);
    const math::Vector3<T> h = box.halfExtents();
    if (detail::isInHalfExtents(query.local, h)) {
        return p;
    }
    const math::Vector3<T> clamped{detail::clampToHalfExtent(query.local.x, h.x),
                                   detail::clampToHalfExtent(query.local.y, h.y),
                                   detail::clampToHalfExtent(query.local.z, h.z)};
    return math::rotate(query.qHat, clamped) + box.pose().translation;
}

/// Negative inside, zero on the surface, positive outside; never negative if a half-extent is 0.
template <class T>
[[nodiscard]] T signedDistance(const Box<T>& box, const math::Vector3<T>& p) {
    ARNSF_ASSERT_EXPENSIVE(math::isFinite(p));
    return detail::signedDistanceToHalfExtents(detail::toBoxFrame(box, p).local, box.halfExtents());
}

/// Distance to the solid: `max(signedDistance(box, p), 0)`.
template <class T>
[[nodiscard]] T distance(const Box<T>& box, const math::Vector3<T>& p) {
    return std::max(signedDistance(box, p), T{0});
}

/// Whether `p` belongs to the closed box, evaluated with zero tolerance.
template <class T>
[[nodiscard]] bool contains(const Box<T>& box, const math::Vector3<T>& p) {
    ARNSF_ASSERT_EXPENSIVE(math::isFinite(p));
    return detail::isInHalfExtents(detail::toBoxFrame(box, p).local, box.halfExtents());
}

/// `signedDistance(box, p) ≤ tolerance` (inclusive). The tolerance is an absolute length; a
/// negative one shrinks the set.
template <class T>
[[nodiscard]] bool contains(const Box<T>& box, const math::Vector3<T>& p, T tolerance) {
    ARNSF_ASSERT_EXPENSIVE(math::isFinite(tolerance));
    return signedDistance(box, p) <= tolerance;
}

}  // namespace arnsf::geometry
