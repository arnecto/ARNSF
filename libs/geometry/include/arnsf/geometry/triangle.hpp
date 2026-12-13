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

/// Barycentric coordinates: the weights `u, v, w` of the vertices `a, b, c`, in that order.
/// Mathematically `u + v + w = 1`; computed weights are not renormalized, so their floating-point
/// sum need not equal 1 exactly.
template <class T>
struct Barycentric {
    static_assert(detail::kSupportedScalar<T>, "arnsf::geometry supports float and double only");

    T u{};
    T v{};
    T w{};
};

using Barycentricf = Barycentric<float>;
using Barycentricd = Barycentric<double>;

/// A point of a triangle and its barycentric coordinates (§8.5.5.1).
template <class T>
struct TriangleClosestPoint {
    static_assert(detail::kSupportedScalar<T>, "arnsf::geometry supports float and double only");

    math::Vector3<T> point{};
    Barycentric<T> barycentric{};
};

using TriangleClosestPointf = TriangleClosestPoint<float>;
using TriangleClosestPointd = TriangleClosestPoint<double>;

static_assert(std::is_aggregate_v<Triangled>);
static_assert(std::is_trivially_copyable_v<Triangled> && std::is_standard_layout_v<Triangled>);
static_assert(std::is_aggregate_v<Barycentricd> && std::is_aggregate_v<TriangleClosestPointd>);
static_assert(std::is_trivially_copyable_v<TriangleClosestPointd> && std::is_standard_layout_v<TriangleClosestPointd>);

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

/// The same triangle with the opposite orientation: vertex order `a, c, b` (§8.5.5.5), so the
/// normal is negated.
///
/// Preconditions: `isValid(triangle)` (expensive assert). With assertions disabled, the result of
/// a violation is unspecified.
template <class T>
[[nodiscard]] Triangle<T> flipped(const Triangle<T>& triangle) {
    ARNSF_ASSERT_EXPENSIVE(isValid(triangle));
    return {triangle.a, triangle.c, triangle.b};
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

// Point queries, compiled into `arnsf_geometry` and explicitly instantiated for `float` and
// `double`. Preconditions: `isValid(triangle)` and finite `p` (expensive asserts). With assertions
// disabled, the result of a violation is unspecified.

/// The closest point of the closed triangle to `p` (§8.5.5.1). The candidates are the closest
/// points of the edges `ab`, `bc`, `ca` and, if the triangle is not degenerate (`isDegenerate`
/// with `degeneracy` 0) and the computed projection of `p` lies inside all three edges, the point
/// of the face. The face candidate is kept unless an edge is strictly closer by computed distance;
/// among the edges a later one replaces an earlier one only if strictly closer, in the order
/// `ab`, `bc`, `ca`.
///
/// The weights are non-negative; for an edge candidate the weight of the opposite vertex is
/// exactly 0. Every finite input is accepted and nothing is divided by zero. Numerical accuracy
/// and representable range are UNVERIFIED (§8.5.6.12) and no accuracy guarantee is given. In
/// particular, when `p` is very far from the triangle the computed distances of different
/// candidates can round to the same value, and the order above, not the true distance, then
/// decides.
template <class T>
[[nodiscard]] TriangleClosestPoint<T> closestPoint(const Triangle<T>& triangle, const math::Vector3<T>& p);

/// `‖p − closestPoint(triangle, p).point‖` (§8.5.5.2), computed with a scaled norm; `+∞` if it
/// exceeds the largest finite value. Accuracy and range UNVERIFIED; preconditions as
/// `closestPoint`.
template <class T>
[[nodiscard]] T distance(const Triangle<T>& triangle, const math::Vector3<T>& p);

/// Barycentric coordinates of the projection of `p` onto the plane of the triangle (§8.5.6.6,
/// Lemma B). A weight is negative when the projection lies beyond the opposite edge.
///
/// Returns `nullopt` if the triangle is degenerate (`isDegenerate(triangle, degeneracy)`) or an
/// intermediate or weight is not finite. While the vertex and point coordinates are at most half
/// the largest finite value in magnitude and `‖p − a‖ ≤ 2^⌊emax/4⌋·L` (`L` the longest edge),
/// `nullopt` means degenerate (CONDITIONAL); outside these conditions it can also mean "not
/// representable".
///
/// Preconditions as above, and `degeneracy` in [0, 1] (asserted).
template <class T>
[[nodiscard]] std::optional<Barycentric<T>> tryBarycentric(const Triangle<T>& triangle, const math::Vector3<T>& p,
                                                           T degeneracy = T{0});

}  // namespace arnsf::geometry
