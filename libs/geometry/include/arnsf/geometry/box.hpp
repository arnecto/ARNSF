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

}  // namespace arnsf::geometry
