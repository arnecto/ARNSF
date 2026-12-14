// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Intersections of lines, rays, segments and planes with planes, and of rays and segments with
/// triangles (TECHNICAL_SPECIFICATION §8.5.5.4, §8.5.6.5, §8.5.6.8): result types, tolerances and
/// the `intersect` overloads, which are compiled into `arnsf_geometry` and explicitly
/// instantiated for `float` and `double`.

#include <arnsf/geometry/detail/scalar.hpp>
#include <arnsf/geometry/line.hpp>
#include <arnsf/geometry/plane.hpp>
#include <arnsf/geometry/ray.hpp>
#include <arnsf/geometry/segment.hpp>
#include <arnsf/geometry/triangle.hpp>
#include <arnsf/math/vector3.hpp>

#include <type_traits>
#include <variant>

namespace arnsf::geometry {

/// Caller tolerances of the intersection procedures (§8.5.6.2, P1), each 0 by default. The
/// procedures add their own rounding allowances.
///
/// Preconditions (asserted by every operation that takes it): `angular` in [0, ½], `degeneracy`
/// in [0, 1], `distance` not negative, all finite.
template <class T>
struct IntersectionTolerances {
    static_assert(detail::kSupportedScalar<T>, "arnsf::geometry supports float and double only");

    T angular{};     ///< A sine: how far from parallel still counts as parallel.
    T degeneracy{};  ///< A shape ratio of a triangle; used by the triangle operations only.
    T distance{};    ///< A length: how far from a (triangle) plane still counts as in it.
};

using IntersectionTolerancesf = IntersectionTolerances<float>;
using IntersectionTolerancesd = IntersectionTolerances<double>;

/// No intersection: the primitives are certified disjoint, or the exact configuration lies in
/// the band of that decision (§8.5.6.9, Lemma BC).
struct NoIntersection {};

/// The triangle is degenerate by the DEG procedure with the `degeneracy` tolerance (§8.5.6.6).
struct DegenerateTriangle {};

/// The line, ray or segment is parallel to the plane and its origin or start lies in it, both
/// within tolerance (§8.5.6.10).
struct ContainedInPlane {};

/// Classified parallel, but neither in the plane nor coincident. This is no claim of
/// disjointness (§8.5.6.10).
struct ParallelWithinTolerance {};

/// An intersection point and its parameter on the line, ray or segment (§8.5.4): a signed length
/// along the unit direction of a `Line` or `Ray`, a fraction in [0, 1] of a `Segment`.
template <class T>
struct ParametricPoint {
    static_assert(detail::kSupportedScalar<T>, "arnsf::geometry supports float and double only");

    T t{};
    math::Vector3<T> point{};
};

using ParametricPointf = ParametricPoint<float>;
using ParametricPointd = ParametricPoint<double>;

/// A ray or segment crossing a triangle (§8.5.5.4): the parameter `t` (§8.5.4), the point and the
/// barycentric weights of `a`, `b`, `c`. Each weight is in [0, 1] and their sum is 1 to rounding
/// (Lemma W); the accuracy of the individual weights is UNVERIFIED (§8.5.6.12).
///
/// A hit that no certificate of §8.5.6.9 covers can lie within the stated band just outside an
/// edge, behind a ray origin or beyond a segment endpoint (§8.5.6.10). Certificates are not
/// reported.
template <class T>
struct TriangleHit {
    static_assert(detail::kSupportedScalar<T>, "arnsf::geometry supports float and double only");

    T t{};
    math::Vector3<T> point{};
    Barycentric<T> barycentric{};
};

using TriangleHitf = TriangleHit<float>;
using TriangleHitd = TriangleHit<double>;

/// A ray or segment treated as lying in the triangle plane, within tolerance: the parameters `t`
/// of its domain at which the projected point lies in the closed triangle,
/// `0 ≤ tEnter ≤ tExit`. For a ray the interval is also limited to `T_max`, a bound on the distance
/// from the origin to every point of the triangle (§8.5.6.8, T7). When the ray is accepted as
/// parallel or in the plane through a tolerance (`angular` or `distance`) or a large rounding
/// allowance, this limit can cut the interval short, or leave none. This is an interval of
/// parameters, not a length; a zero-length segment in the triangle gives {0, 1}. Its accuracy is
/// CONDITIONAL (§8.5.6.10).
template <class T>
struct CoplanarIntersection {
    static_assert(detail::kSupportedScalar<T>, "arnsf::geometry supports float and double only");

    T tEnter{};
    T tExit{};
};

using CoplanarIntersectionf = CoplanarIntersection<float>;
using CoplanarIntersectiond = CoplanarIntersection<double>;

/// The planes coincide within the configured tolerances, measured from the frame origin
/// (§8.5.6.10).
struct CoincidentPlanes {
    bool sameOrientation{};  ///< `dot(first.normal(), second.normal()) > 0`.
};

template <class T>
using LinePlaneIntersection = std::variant<ParallelWithinTolerance, ParametricPoint<T>, ContainedInPlane>;

template <class T>
using RayPlaneIntersection =
    std::variant<NoIntersection, ParametricPoint<T>, ContainedInPlane, ParallelWithinTolerance>;

template <class T>
using SegmentPlaneIntersection =
    std::variant<NoIntersection, ParametricPoint<T>, ContainedInPlane, ParallelWithinTolerance>;

template <class T>
using PlanePlaneIntersection = std::variant<ParallelWithinTolerance, Line<T>, CoincidentPlanes>;

template <class T>
using RayTriangleIntersection =
    std::variant<NoIntersection, TriangleHit<T>, CoplanarIntersection<T>, DegenerateTriangle, ParallelWithinTolerance>;

template <class T>
using SegmentTriangleIntersection =
    std::variant<NoIntersection, TriangleHit<T>, CoplanarIntersection<T>, DegenerateTriangle, ParallelWithinTolerance>;

static_assert(std::is_trivially_copyable_v<ParametricPoint<double>>);
static_assert(std::is_trivially_copyable_v<RayTriangleIntersection<double>>);
static_assert(std::is_trivially_copyable_v<PlanePlaneIntersection<double>>);

// Intersection operations. The overload without tolerances uses the defaults (all zero).
//
// Preconditions (asserted): every coordinate of the line or ray origin, of the segment endpoints
// and of the triangle vertices, and every plane distance, is at most `B_T = 2^(emax − p)` in
// magnitude (§8.5.6.3); the tolerances as stated at `IntersectionTolerances`. With assertions
// disabled, the result of a violation is unspecified.
//
// The classifications and bands are those of §8.5.6; a parallel classification is within
// tolerance, not an exact statement.

/// `ParametricPoint` (any `t`) if the line is certified non-parallel; otherwise
/// `ContainedInPlane` or `ParallelWithinTolerance` according to the origin.
template <class T>
[[nodiscard]] LinePlaneIntersection<T> intersect(const Line<T>& line, const Plane<T>& plane);
template <class T>
[[nodiscard]] LinePlaneIntersection<T> intersect(const Line<T>& line, const Plane<T>& plane,
                                                 const IntersectionTolerances<T>& tolerances);

/// As for a line, with `NoIntersection` if the non-parallel ray points away from the plane, and
/// `t ≥ 0` (never `−0`) for a `ParametricPoint`.
///
/// Against a plane, what `NoIntersection` guarantees for a ray or segment (disjointness when the
/// decision is certified, otherwise its band; for a zero-length segment, its certificate) is
/// CONDITIONAL, not proven, for both operations: the underflow step is a term count (§8.5.6.12,
/// rows 13 and 27).
template <class T>
[[nodiscard]] RayPlaneIntersection<T> intersect(const Ray<T>& ray, const Plane<T>& plane);
template <class T>
[[nodiscard]] RayPlaneIntersection<T> intersect(const Ray<T>& ray, const Plane<T>& plane,
                                                const IntersectionTolerances<T>& tolerances);

/// `NoIntersection` if both endpoints are strictly on one side; a `ParametricPoint` has
/// `t` in [0, 1]. A zero-length segment is a point: `ParametricPoint` with `t = 0` if it lies in
/// the plane, otherwise `NoIntersection`; it is never `ContainedInPlane`.
template <class T>
[[nodiscard]] SegmentPlaneIntersection<T> intersect(const Segment<T>& segment, const Plane<T>& plane);
template <class T>
[[nodiscard]] SegmentPlaneIntersection<T> intersect(const Segment<T>& segment, const Plane<T>& plane,
                                                    const IntersectionTolerances<T>& tolerances);

/// A `Line` if the planes are certified non-parallel, with direction
/// `normalize(first.normal() × second.normal())` and the point of the line closest to the frame
/// origin as `origin()`; otherwise `CoincidentPlanes` or `ParallelWithinTolerance`.
///
/// The numerical accuracy of the returned line is UNVERIFIED (§8.5.6.12); for nearly parallel
/// planes the error of its direction grows roughly as ε/angle (an estimate).
template <class T>
[[nodiscard]] PlanePlaneIntersection<T> intersect(const Plane<T>& first, const Plane<T>& second);
template <class T>
[[nodiscard]] PlanePlaneIntersection<T> intersect(const Plane<T>& first, const Plane<T>& second,
                                                  const IntersectionTolerances<T>& tolerances);

/// Triangles are double-sided and closed. `DegenerateTriangle` if the triangle is degenerate. If
/// the ray is classified parallel to the triangle plane: `ParallelWithinTolerance` if its origin
/// is off the plane, otherwise `CoplanarIntersection` or `NoIntersection`. Otherwise a
/// `TriangleHit` with `t ≥ 0` or `NoIntersection`.
template <class T>
[[nodiscard]] RayTriangleIntersection<T> intersect(const Ray<T>& ray, const Triangle<T>& triangle);
template <class T>
[[nodiscard]] RayTriangleIntersection<T> intersect(const Ray<T>& ray, const Triangle<T>& triangle,
                                                   const IntersectionTolerances<T>& tolerances);

/// As for a ray, on the domain `t` in [0, 1].
///
/// A zero-length segment is a point:
/// `CoplanarIntersection{0, 1}` if it lies in the plane within tolerance and inside the closed
/// triangle, otherwise `NoIntersection`. The inside verdict of such a point has no certificate and
/// no band, and with a large `distance` tolerance a point far above a small triangle can be
/// reported inside although its projection is outside (§8.5.6.12, ADR-039).
template <class T>
[[nodiscard]] SegmentTriangleIntersection<T> intersect(const Segment<T>& segment, const Triangle<T>& triangle);
template <class T>
[[nodiscard]] SegmentTriangleIntersection<T> intersect(const Segment<T>& segment, const Triangle<T>& triangle,
                                                       const IntersectionTolerances<T>& tolerances);

}  // namespace arnsf::geometry
