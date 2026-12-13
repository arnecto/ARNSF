// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Intersections of lines, rays, segments and planes with planes (TECHNICAL_SPECIFICATION
/// §8.5.5.4, §8.5.6.5, §8.5.6.8): result types, tolerances and the `intersect` overloads, which
/// are compiled into `arnsf_geometry` and explicitly instantiated for `float` and `double`.

#include <arnsf/geometry/detail/scalar.hpp>
#include <arnsf/geometry/line.hpp>
#include <arnsf/geometry/plane.hpp>
#include <arnsf/geometry/ray.hpp>
#include <arnsf/geometry/segment.hpp>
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
    T degeneracy{};  ///< A shape ratio of a triangle; not used by the plane operations.
    T distance{};    ///< A length: how far from a plane still counts as in it.
};

using IntersectionTolerancesf = IntersectionTolerances<float>;
using IntersectionTolerancesd = IntersectionTolerances<double>;

/// No intersection: the primitives are certified disjoint, or the exact configuration lies in
/// the band of that decision (§8.5.6.9, Lemma BC).
struct NoIntersection {};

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

static_assert(std::is_trivially_copyable_v<ParametricPoint<double>>);
static_assert(std::is_trivially_copyable_v<PlanePlaneIntersection<double>>);

// Intersection operations. The overload without tolerances uses the defaults (all zero).
//
// Preconditions (asserted): every coordinate of the line or ray origin or of the segment
// endpoints, and every plane distance, is at most `B_T = 2^(emax − p)` in magnitude (§8.5.6.3);
// the tolerances as stated at `IntersectionTolerances`. With assertions disabled, the result of a
// violation is unspecified.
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

}  // namespace arnsf::geometry
