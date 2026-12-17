// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Plane `{x : dot(normal, x) = distance}` in Hessian normal form (TECHNICAL_SPECIFICATION
/// §8.5.4, §8.5.5.6, §8.5.6.5). The positive side is the half-space `normal` points into. The
/// signed distance of the plane from the frame origin along `normal` is `distance/‖normal‖`.
///
/// A `Plane` has a finite `isUnit` normal and a finite `distance` by construction. The stored
/// normal need not be exactly unit: a private factor `k̂ = 1/‖normal‖` corrects for it. The
/// factories and the point queries are compiled into `arnsf_geometry` (§8.5.2; ADR-030).

#include <arnsf/core/assert.hpp>
#include <arnsf/geometry/detail/rigid.hpp>
#include <arnsf/geometry/detail/scalar.hpp>
#include <arnsf/geometry/triangle.hpp>
#include <arnsf/math/quaternion.hpp>
#include <arnsf/math/transform.hpp>
#include <arnsf/math/vector3.hpp>

#include <cmath>
#include <optional>
#include <type_traits>

namespace arnsf::geometry {

namespace detail {
/// Read-only access to the private state of `Plane`, defined only in the sources of
/// `arnsf_geometry` (§8.5.5). Not part of the public API.
struct PlaneAccess;
}  // namespace detail

template <class T>
class Plane {
    static_assert(detail::kSupportedScalar<T>, "arnsf::geometry supports float and double only");

public:
    /// The plane `z = 0`: normal +Z, distance 0.
    constexpr Plane() noexcept = default;

    /// `distance = dot(normal, point)`. `nullopt` if an input is non-finite, `normal` fails
    /// `isUnit` (validated, not normalized) or the distance is not finite.
    [[nodiscard]] static std::optional<Plane> tryFromPointNormal(const math::Vector3<T>& point,
                                                                 const math::Vector3<T>& normal) noexcept;

    /// As above with `normal` normalized explicitly (`math::tryNormalize`). `nullopt` if `normal`
    /// is zero or non-finite, or the point or the distance is not finite.
    [[nodiscard]] static std::optional<Plane> tryNormalizingFromPointNormal(const math::Vector3<T>& point,
                                                                            const math::Vector3<T>& normal) noexcept;

    /// As above, and also `nullopt` if `length(normal) < minLength` (absolute, not validated).
    [[nodiscard]] static std::optional<Plane> tryNormalizingFromPointNormal(const math::Vector3<T>& point,
                                                                            const math::Vector3<T>& normal,
                                                                            T minLength) noexcept;

    /// `nullopt` if an input is non-finite or `normal` fails `isUnit` (validated, not normalized).
    [[nodiscard]] static std::optional<Plane> tryFromNormalDistance(const math::Vector3<T>& normal,
                                                                    T distance) noexcept;

    /// The plane through `a, b, c`, with the right-hand normal of `(b − a) × (c − a)`
    /// (`tryNormal`, degeneracy tolerance 0). `nullopt` if an input is non-finite, the points are
    /// degenerate or the distance is not finite (§8.5.6.6).
    [[nodiscard]] static std::optional<Plane> tryFromPoints(const math::Vector3<T>& a, const math::Vector3<T>& b,
                                                            const math::Vector3<T>& c) noexcept;

    /// As above with a degeneracy tolerance. Precondition (asserted): `degeneracy` in [0, 1].
    [[nodiscard]] static std::optional<Plane> tryFromPoints(const math::Vector3<T>& a, const math::Vector3<T>& b,
                                                            const math::Vector3<T>& c, T degeneracy);

    [[nodiscard]] constexpr math::Vector3<T> normal() const noexcept { return m_normal; }
    /// The stored offset of the plane equation.
    [[nodiscard]] constexpr T distance() const noexcept { return m_distance; }

    /// Exact member-wise IEEE equality, not geometric equivalence.
    [[nodiscard]] friend constexpr bool operator==(const Plane&, const Plane&) noexcept = default;

private:
    friend struct detail::PlaneAccess;

    constexpr Plane(const math::Vector3<T>& normal, T distance, T factor) noexcept
        : m_normal(normal), m_distance(distance), m_factor(factor) {}

    /// The single place that computes `k̂` from the stored normal (§8.5.6.5).
    [[nodiscard]] static Plane make(const math::Vector3<T>& normal, T distance) noexcept;

    math::Vector3<T> m_normal{math::Vector3<T>::unitZ()};
    T m_distance{};
    T m_factor{T{1}};  // k̂
};

using Planef = Plane<float>;
using Planed = Plane<double>;

static_assert(!std::is_aggregate_v<Planed>);
static_assert(std::is_trivially_copyable_v<Planed> && std::is_standard_layout_v<Planed>);

/// Always `true`: a `Plane` is valid by construction.
template <class T>
[[nodiscard]] constexpr bool isValid(const Plane<T>& /*plane*/) noexcept {
    return true;
}

/// The same plane with the opposite orientation (§8.5.5.5): normal `−normal`, distance
/// `−distance`, so `signedDistance` changes sign. Negation is exact and `‖−normal‖²` has the same
/// terms as `‖normal‖²`, so under uniform contraction (§8.5.6.11, row 5: CONDITIONAL; ARNSF's
/// production flags give it) the recomputed factor `k̂` equals that of the input and
/// `flipped(flipped(plane)) == plane`. Wide contract.
template <class T>
[[nodiscard]] Plane<T> flipped(const Plane<T>& plane) noexcept {
    const std::optional<Plane<T>> result = Plane<T>::tryFromNormalDistance(-plane.normal(), -plane.distance());
    return result ? *result : Plane<T>{};  // Engaged under uniform contraction: same checks.
}

/// The plane `inB` expressed in frame A (§8.5.5.6): the normal is rotated with the renormalized
/// rotation and normalized again (`n′`); the offset becomes `distance/‖normal‖ + dot(n′, t)`.
/// The identity need not return a bitwise equal plane. Numerical accuracy: UNVERIFIED.
///
/// Preconditions (asserted): finite translation and `isUnit` rotation; translation components and
/// `|inB.distance()|` at most `B_T = 2^(emax − p)`. With assertions disabled, a violation that
/// makes the result invalid returns the default plane.
template <class T>
[[nodiscard]] Plane<T> transformed(const math::Transform<T>& t_ab, const Plane<T>& inB) {
    ARNSF_ASSERT(detail::isValidTransform(t_ab));
    ARNSF_ASSERT(detail::isWithinMagnitude(t_ab.translation));
    ARNSF_ASSERT(std::abs(inB.distance()) <= detail::kMaxInputMagnitude<T>);
    const math::Quaternion<T> qHat = math::normalize(t_ab.rotation);
    const std::optional<math::Vector3<T>> normal = math::tryNormalize(math::rotate(qHat, inB.normal()));
    if (!normal) {
        return Plane<T>{};
    }
    const T offset = inB.distance() / math::length(inB.normal()) + math::dot(*normal, t_ab.translation);
    const std::optional<Plane<T>> result = Plane<T>::tryFromNormalDistance(*normal, offset);
    return result ? *result : Plane<T>{};
}

// Point queries (§8.5.6.5), compiled, explicitly instantiated for `float` and `double`. The group
// {p, distance} is scaled by a power of two, so results are in world units. Bounds (PROVEN under
// the assumptions of §8.5.6.1; see §8.5.6.5 for the exact expressions): finiteness is guaranteed
// only when every coordinate and the distance are at most Ω/4 in magnitude.
//
// Precondition (expensive assert): `p` is finite. With assertions disabled, the result of a
// violation is unspecified.

/// `(dot(normal, p) − distance)/‖normal‖`, positive on the side the normal points to.
template <class T>
[[nodiscard]] T signedDistance(const Plane<T>& plane, const math::Vector3<T>& p);

/// `|signedDistance(plane, p)|`.
template <class T>
[[nodiscard]] T distance(const Plane<T>& plane, const math::Vector3<T>& p);

/// The orthogonal projection of `p` onto the plane.
template <class T>
[[nodiscard]] math::Vector3<T> closestPoint(const Plane<T>& plane, const math::Vector3<T>& p);

}  // namespace arnsf::geometry
