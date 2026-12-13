// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Closed triangle with vertices `a, b, c` (TECHNICAL_SPECIFICATION §8.5.4, §8.5.5.6). Its
/// normal is `normalize((b − a) × (c − a))`: counter-clockwise vertices seen from the side the
/// normal points to (right-hand rule, §8.1).
///
/// `Triangle` is an aggregate with public members `a, b, c` (in that order); finiteness is a
/// precondition of the operations, checkable with `isValid`. Zero-area triangles are valid.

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
struct Triangle {
    static_assert(detail::kSupportedScalar<T>, "arnsf::geometry supports float and double only");

    math::Vector3<T> a{};
    math::Vector3<T> b{};
    math::Vector3<T> c{};

    /// Exact member-wise IEEE equality, not geometric equivalence.
    [[nodiscard]] friend constexpr bool operator==(const Triangle&, const Triangle&) noexcept = default;
};

using Trianglef = Triangle<float>;
using Triangled = Triangle<double>;

static_assert(std::is_aggregate_v<Triangled>);
static_assert(std::is_trivially_copyable_v<Triangled> && std::is_standard_layout_v<Triangled>);

/// All coordinates finite; zero-area triangles are valid.
template <class T>
[[nodiscard]] bool isValid(const Triangle<T>& triangle) noexcept {
    return math::isFinite(triangle.a) && math::isFinite(triangle.b) && math::isFinite(triangle.c);
}

/// The triangle `inB` expressed in frame A (§8.5.5.6), vertex order unchanged. The rotation is
/// renormalized, so the identity need not return a bitwise equal triangle. Numerical accuracy:
/// UNVERIFIED.
///
/// Preconditions (asserted): finite translation and `isUnit` rotation; `isValid(inB)`; point and
/// translation components at most `B_T = 2^(emax − p)` in magnitude. With assertions disabled,
/// the result of a violation is unspecified.
template <class T>
[[nodiscard]] Triangle<T> transformed(const math::Transform<T>& t_ab, const Triangle<T>& inB) {
    ARNSF_ASSERT(detail::isValidTransform(t_ab));
    ARNSF_ASSERT(detail::isWithinMagnitude(t_ab.translation));
    ARNSF_ASSERT(isValid(inB));
    ARNSF_ASSERT(detail::isWithinMagnitude(inB.a) && detail::isWithinMagnitude(inB.b) &&
                 detail::isWithinMagnitude(inB.c));
    const math::Quaternion<T> qHat = math::normalize(t_ab.rotation);
    return {detail::transformedPoint(qHat, t_ab.translation, inB.a),
            detail::transformedPoint(qHat, t_ab.translation, inB.b),
            detail::transformedPoint(qHat, t_ab.translation, inB.c)};
}

// Degeneracy and normal (procedure DEG, §8.5.6.6), compiled into `arnsf_geometry` and explicitly
// instantiated for `float` and `double`. Every finite input is supported.
//
// Preconditions: `isValid(triangle)` (expensive assert); `degeneracy` in [0, 1] (asserted). With
// assertions disabled, the result of a violation is unspecified.

/// Whether the shape ratio of the triangle is zero within `degeneracy` plus the rounding
/// allowance of §8.5.6.6.
template <class T>
[[nodiscard]] bool isDegenerate(const Triangle<T>& triangle, T degeneracy = T{0});

/// The unit normal of `(b − a) × (c − a)`; `nullopt` if and only if `isDegenerate`.
template <class T>
[[nodiscard]] std::optional<math::Vector3<T>> tryNormal(const Triangle<T>& triangle, T degeneracy = T{0});

}  // namespace arnsf::geometry
