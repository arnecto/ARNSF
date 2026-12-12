// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Closed solid ball `{x : ‖x − center‖ ≤ radius}` (TECHNICAL_SPECIFICATION §8.5.4, §8.5.5.6).
///
/// A `Sphere` has a finite center and a finite `radius ≥ 0` by construction; `radius == 0` is a
/// valid point.

#include <arnsf/core/assert.hpp>
#include <arnsf/geometry/detail/ball.hpp>
#include <arnsf/geometry/detail/rigid.hpp>
#include <arnsf/geometry/detail/scalar.hpp>
#include <arnsf/math/quaternion.hpp>
#include <arnsf/math/scalar.hpp>
#include <arnsf/math/transform.hpp>
#include <arnsf/math/vector3.hpp>

#include <algorithm>
#include <optional>
#include <type_traits>

namespace arnsf::geometry {

template <class T>
class Sphere {
    static_assert(detail::kSupportedScalar<T>, "arnsf::geometry supports float and double only");

public:
    /// Center at the frame origin, radius 0.
    constexpr Sphere() noexcept = default;

    /// `nullopt` if the center or the radius is non-finite or the radius is negative.
    [[nodiscard]] static std::optional<Sphere> tryFromCenterRadius(const math::Vector3<T>& center, T radius) noexcept {
        if (!math::isFinite(center) || !math::isFinite(radius) || !(radius >= T{0})) {
            return std::nullopt;
        }
        return Sphere{center, radius};
    }

    [[nodiscard]] constexpr math::Vector3<T> center() const noexcept { return m_center; }
    [[nodiscard]] constexpr T radius() const noexcept { return m_radius; }

    /// Exact member-wise IEEE equality, not geometric equivalence.
    [[nodiscard]] friend constexpr bool operator==(const Sphere&, const Sphere&) noexcept = default;

private:
    constexpr Sphere(const math::Vector3<T>& center, T radius) noexcept : m_center(center), m_radius(radius) {}

    math::Vector3<T> m_center{};
    T m_radius{};
};

using Spheref = Sphere<float>;
using Sphered = Sphere<double>;

static_assert(!std::is_aggregate_v<Sphered>);
static_assert(std::is_trivially_copyable_v<Sphered> && std::is_standard_layout_v<Sphered>);

/// Always `true`: a `Sphere` is valid by construction.
template <class T>
[[nodiscard]] constexpr bool isValid(const Sphere<T>& /*sphere*/) noexcept {
    return true;
}

/// The sphere `inB` expressed in frame A (§8.5.5.6); the radius is unchanged. The rotation is
/// renormalized, so the identity need not return a bitwise equal sphere. Numerical accuracy:
/// UNVERIFIED.
///
/// Preconditions (asserted): finite translation and `isUnit` rotation; center and translation
/// components at most `B_T = 2^(emax − p)` in magnitude. With assertions disabled, a violation
/// that makes the result invalid returns the default sphere.
template <class T>
[[nodiscard]] Sphere<T> transformed(const math::Transform<T>& t_ab, const Sphere<T>& inB) {
    ARNSF_ASSERT(detail::isValidTransform(t_ab));
    ARNSF_ASSERT(detail::isWithinMagnitude(t_ab.translation));
    ARNSF_ASSERT(detail::isWithinMagnitude(inB.center()));
    const math::Quaternion<T> qHat = math::normalize(t_ab.rotation);
    const std::optional<Sphere<T>> result =
        Sphere<T>::tryFromCenterRadius(detail::transformedPoint(qHat, t_ab.translation, inB.center()), inB.radius());
    return result ? *result : Sphere<T>{};
}

// Point queries (§8.5.5.1–§8.5.5.3). They refer to the closed solid ball. Numerical accuracy and
// representable range: UNVERIFIED; "true if and only if" describes the mathematical contract,
// which the floating-point result may miss near the surface, for degenerate shapes and for
// extreme magnitudes; intermediate overflow or underflow can make a result non-finite or wrong.
//
// Preconditions (expensive asserts): `p` and `tolerance` are finite. With assertions disabled,
// the result of a violation is unspecified.

/// `p` itself if it is inside; otherwise the point of the surface towards `p`.
template <class T>
[[nodiscard]] math::Vector3<T> closestPoint(const Sphere<T>& sphere, const math::Vector3<T>& p) {
    ARNSF_ASSERT_EXPENSIVE(math::isFinite(p));
    return detail::closestPointOfBall(sphere.center(), sphere.radius(), p);
}

/// Negative inside, zero on the surface, positive outside.
template <class T>
[[nodiscard]] T signedDistance(const Sphere<T>& sphere, const math::Vector3<T>& p) {
    ARNSF_ASSERT_EXPENSIVE(math::isFinite(p));
    return detail::signedDistanceToBall(sphere.center(), sphere.radius(), p);
}

/// Distance to the solid: `max(signedDistance(sphere, p), 0)`.
template <class T>
[[nodiscard]] T distance(const Sphere<T>& sphere, const math::Vector3<T>& p) {
    return std::max(signedDistance(sphere, p), T{0});
}

/// Whether `p` belongs to the closed solid, evaluated with zero tolerance on squared lengths.
template <class T>
[[nodiscard]] bool contains(const Sphere<T>& sphere, const math::Vector3<T>& p) {
    ARNSF_ASSERT_EXPENSIVE(math::isFinite(p));
    return detail::isInBall(sphere.center(), sphere.radius(), p);
}

/// `signedDistance(sphere, p) ≤ tolerance` (inclusive). The tolerance is an absolute length; a
/// negative one shrinks the set.
template <class T>
[[nodiscard]] bool contains(const Sphere<T>& sphere, const math::Vector3<T>& p, T tolerance) {
    ARNSF_ASSERT_EXPENSIVE(math::isFinite(tolerance));
    return signedDistance(sphere, p) <= tolerance;
}

}  // namespace arnsf::geometry
