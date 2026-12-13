// SPDX-License-Identifier: Apache-2.0
//
// Line, ray, segment and plane intersections with a plane (TECHNICAL_SPECIFICATION §8.5.6.5,
// §8.5.6.8). The operation order follows the specification; the rounding allowances depend on it.

#include <arnsf/geometry/intersection.hpp>

#include "plane_access.hpp"
#include "scaling.hpp"

#include <arnsf/core/assert.hpp>

#include <cmath>
#include <limits>
#include <optional>

namespace arnsf::geometry {
namespace {

template <class T>
inline constexpr T kEpsilon = std::numeric_limits<T>::epsilon();

/// The exponent `e` of a group with largest magnitude `m` (S1). The zero branch is 0, so
/// `ilogb(0)` is never called; a non-finite `m` (only with assertions disabled) is left alone.
template <class T>
[[nodiscard]] int groupExponent(T m) noexcept {
    return (m == T{0} || !std::isfinite(m)) ? 0 : std::ilogb(m);
}

template <class T>
void checkPreconditions(const Plane<T>& plane, const IntersectionTolerances<T>& tolerances) {
    ARNSF_ASSERT(tolerances.angular >= T{0} && tolerances.angular <= T(0.5));
    ARNSF_ASSERT(tolerances.degeneracy >= T{0} && tolerances.degeneracy <= T{1});
    ARNSF_ASSERT(tolerances.distance >= T{0} && tolerances.distance <= std::numeric_limits<T>::max());
    ARNSF_ASSERT(std::abs(plane.distance()) <= detail::kMaxInputMagnitude<T>);
}

/// Criterion P (§8.5.6.5): whether `x` lies in the plane, in the group {x, dist}.
template <class T>
[[nodiscard]] bool isInPlane(const Plane<T>& plane, const math::Vector3<T>& x, T tolerance) noexcept {
    const math::Vector3<T> n = plane.normal();
    const T factor = detail::PlaneAccess::factor(plane);
    const int e = groupExponent(detail::larger(detail::maxAbs(x), std::abs(plane.distance())));
    const math::Vector3<T> scaled = detail::scaledBy(x, -e);
    const T signedDistance = (detail::dotProduct(n, scaled) - std::scalbn(plane.distance(), -e)) * factor;
    const T sigma = (std::abs(n.x * scaled.x) + std::abs(n.y * scaled.y)) + std::abs(n.z * scaled.z);
    return std::abs(signedDistance) <= std::scalbn(tolerance, -e) + (T{2} * kEpsilon<T>)*(sigma * factor);
}

/// Criterion A (§8.5.6.5) for a unit direction, given `ŝ = fl(n·d)`.
template <class T>
[[nodiscard]] bool isDirectionParallel(const Plane<T>& plane, T s, T angular) noexcept {
    return std::abs(s) * detail::PlaneAccess::factor(plane) <= angular + T{2} * kEpsilon<T>;
}

/// The height `ĥ_s = fl(n·o_s) ⊖ dist_s` of an origin and the exponent of its group {o, dist}.
template <class T>
struct Height {
    T value{};
    int exponent = 0;
};

template <class T>
[[nodiscard]] Height<T> heightOf(const Plane<T>& plane, const math::Vector3<T>& o) noexcept {
    const int e = groupExponent(detail::larger(detail::maxAbs(o), std::abs(plane.distance())));
    return {detail::dotProduct(plane.normal(), detail::scaledBy(o, -e)) - std::scalbn(plane.distance(), -e), e};
}

/// `origin + direction · t`.
template <class T>
[[nodiscard]] math::Vector3<T> pointAt(const math::Vector3<T>& origin, const math::Vector3<T>& direction,
                                       T t) noexcept {
    const math::Vector3<T> offset = detail::times(direction, t);
    return {origin.x + offset.x, origin.y + offset.y, origin.z + offset.z};
}

/// `a·b − c·d` with a small relative error (Kahan): `fma` recovers the rounding of `c·d`.
template <class T>
[[nodiscard]] T differenceOfProducts(T a, T b, T c, T d) noexcept {
    const T product = c * d;
    const T error = std::fma(-c, d, product);
    const T difference = std::fma(a, b, -product);
    return difference + error;
}

/// The point of the intersection line closest to the frame origin, `(C × V)/‖C‖²` with
/// `C = n₁ × n₂` and `V = d₂n₁ − d₁n₂` (§8.5.6.5; ADR-038). `d₁, d₂` form one group.
template <class T>
[[nodiscard]] math::Vector3<T> lineOrigin(const Plane<T>& first, const Plane<T>& second) noexcept {
    const T d1 = first.distance();
    const T d2 = second.distance();
    if (d1 == T{0} && d2 == T{0}) {
        return {};
    }
    const int e = groupExponent(detail::larger(std::abs(d1), std::abs(d2)));
    const T s1 = std::scalbn(d1, -e);
    const T s2 = std::scalbn(d2, -e);
    const math::Vector3<T> n1 = first.normal();
    const math::Vector3<T> n2 = second.normal();
    const math::Vector3<T> c{differenceOfProducts(n1.y, n2.z, n1.z, n2.y), differenceOfProducts(n1.z, n2.x, n1.x, n2.z),
                             differenceOfProducts(n1.x, n2.y, n1.y, n2.x)};
    const math::Vector3<T> v{differenceOfProducts(s2, n1.x, s1, n2.x), differenceOfProducts(s2, n1.y, s1, n2.y),
                             differenceOfProducts(s2, n1.z, s1, n2.z)};
    const math::Vector3<T> w = detail::crossProduct(c, v);
    const T cSquared = detail::dotProduct(c, c);
    return detail::scaledBy(math::Vector3<T>{w.x / cSquared, w.y / cSquared, w.z / cSquared}, e);
}

}  // namespace

template <class T>
LinePlaneIntersection<T> intersect(const Line<T>& line, const Plane<T>& plane,
                                   const IntersectionTolerances<T>& tolerances) {
    checkPreconditions(plane, tolerances);
    const math::Vector3<T> o = line.origin();
    const math::Vector3<T> d = line.direction();
    ARNSF_ASSERT(detail::isWithinMagnitude(o));

    const T s = detail::dotProduct(plane.normal(), d);
    if (isDirectionParallel(plane, s, tolerances.angular)) {
        if (isInPlane(plane, o, tolerances.distance)) {
            return ContainedInPlane{};
        }
        return ParallelWithinTolerance{};
    }
    const Height<T> h = heightOf(plane, o);
    const T t = h.value == T{0} ? T{0} : std::scalbn(-h.value / s, h.exponent);
    return ParametricPoint<T>{t, pointAt(o, d, t)};
}

template <class T>
RayPlaneIntersection<T> intersect(const Ray<T>& ray, const Plane<T>& plane,
                                  const IntersectionTolerances<T>& tolerances) {
    checkPreconditions(plane, tolerances);
    const math::Vector3<T> o = ray.origin();
    const math::Vector3<T> d = ray.direction();
    ARNSF_ASSERT(detail::isWithinMagnitude(o));

    const T s = detail::dotProduct(plane.normal(), d);
    if (isDirectionParallel(plane, s, tolerances.angular)) {
        if (isInPlane(plane, o, tolerances.distance)) {
            return ContainedInPlane{};
        }
        return ParallelWithinTolerance{};
    }
    const Height<T> h = heightOf(plane, o);
    if ((h.value > T{0} && s > T{0}) || (h.value < T{0} && s < T{0})) {
        return NoIntersection{};
    }
    // The signs decide, not the sign of the computed t, which can underflow to −0.
    T t = h.value == T{0} ? T{0} : std::scalbn(-h.value / s, h.exponent);
    if (t == T{0}) {
        t = T{0};  // −0 becomes +0.
    }
    return ParametricPoint<T>{t, pointAt(o, d, t)};
}

template <class T>
SegmentPlaneIntersection<T> intersect(const Segment<T>& segment, const Plane<T>& plane,
                                      const IntersectionTolerances<T>& tolerances) {
    checkPreconditions(plane, tolerances);
    const math::Vector3<T> a = segment.start;
    const math::Vector3<T> b = segment.end;
    ARNSF_ASSERT(detail::isWithinMagnitude(a) && detail::isWithinMagnitude(b));

    if (a.x == b.x && a.y == b.y && a.z == b.z) {
        if (isInPlane(plane, a, tolerances.distance)) {
            return ParametricPoint<T>{T{0}, a};
        }
        return NoIntersection{};
    }

    const math::Vector3<T> n = plane.normal();
    const T factor = detail::PlaneAccess::factor(plane);
    const math::Vector3<T> axis = detail::subtracted(b, a);
    const math::Vector3<T> scaledAxis = detail::scaledBy(axis, -groupExponent(detail::maxAbs(axis)));
    // Criterion B (§8.5.6.5).
    if (std::abs(detail::dotProduct(n, scaledAxis)) * factor <=
        (tolerances.angular + T{4} * kEpsilon<T>)*std::sqrt(detail::dotProduct(scaledAxis, scaledAxis))) {
        if (isInPlane(plane, a, tolerances.distance)) {
            return ContainedInPlane{};
        }
        return ParallelWithinTolerance{};
    }

    // Signed distances of both endpoints in the common group {start, end, dist}.
    const int e =
        groupExponent(detail::larger(detail::larger(detail::maxAbs(a), detail::maxAbs(b)), std::abs(plane.distance())));
    const T dist = std::scalbn(plane.distance(), -e);
    const T atStart = (detail::dotProduct(n, detail::scaledBy(a, -e)) - dist) * factor;
    const T atEnd = (detail::dotProduct(n, detail::scaledBy(b, -e)) - dist) * factor;
    if ((atStart > T{0} && atEnd > T{0}) || (atStart < T{0} && atEnd < T{0})) {
        return NoIntersection{};
    }
    T t{};
    if (atStart != T{0}) {
        t = atEnd == T{0} ? T{1} : atStart / (atStart - atEnd);
    }
    return ParametricPoint<T>{t, pointAt(a, axis, t)};
}

template <class T>
PlanePlaneIntersection<T> intersect(const Plane<T>& first, const Plane<T>& second,
                                    const IntersectionTolerances<T>& tolerances) {
    checkPreconditions(first, tolerances);
    ARNSF_ASSERT(std::abs(second.distance()) <= detail::kMaxInputMagnitude<T>);
    const math::Vector3<T> n1 = first.normal();
    const math::Vector3<T> n2 = second.normal();

    // PAR.
    const T m1 = std::sqrt(detail::dotProduct(n1, n1));
    const T m2 = std::sqrt(detail::dotProduct(n2, n2));
    const T m = m1 * m2;
    const math::Vector3<T> c = detail::crossProduct(n1, n2);
    if (std::sqrt(detail::dotProduct(c, c)) <= (tolerances.angular + T{2} * kEpsilon<T>)*m) {
        const bool sameOrientation = detail::dotProduct(n1, n2) > T{0};  // ORIENT.
        // COIN.
        const T d1 = first.distance();
        const T d2 = second.distance();
        if (d1 == T{0} && d2 == T{0}) {
            return CoincidentPlanes{sameOrientation};
        }
        const int e = groupExponent(detail::larger(std::abs(d1), std::abs(d2)));
        const T s1 = std::scalbn(d1, -e);
        const T s2 = std::scalbn(d2, -e);
        const math::Vector3<T> v = detail::subtracted(detail::times(n1, s2), detail::times(n2, s1));
        const T p = std::sqrt(detail::dotProduct(v, v));
        const T w = std::abs(s2) * m1 + std::abs(s1) * m2;
        if (p <= std::scalbn(tolerances.distance, -e) * m + (T{2} * kEpsilon<T>)*w) {
            return CoincidentPlanes{sameOrientation};
        }
        return ParallelWithinTolerance{};
    }

    const std::optional<Line<T>> line = Line<T>::tryNormalizing(lineOrigin(first, second), c);
    ARNSF_ASSERT(line.has_value());  // Finite origin inside B_T, and C is not zero.
    if (!line) {
        return ParallelWithinTolerance{};
    }
    return *line;
}

template <class T>
LinePlaneIntersection<T> intersect(const Line<T>& line, const Plane<T>& plane) {
    return intersect(line, plane, IntersectionTolerances<T>{});
}

template <class T>
RayPlaneIntersection<T> intersect(const Ray<T>& ray, const Plane<T>& plane) {
    return intersect(ray, plane, IntersectionTolerances<T>{});
}

template <class T>
SegmentPlaneIntersection<T> intersect(const Segment<T>& segment, const Plane<T>& plane) {
    return intersect(segment, plane, IntersectionTolerances<T>{});
}

template <class T>
PlanePlaneIntersection<T> intersect(const Plane<T>& first, const Plane<T>& second) {
    return intersect(first, second, IntersectionTolerances<T>{});
}

template LinePlaneIntersection<float> intersect<float>(const Line<float>&, const Plane<float>&);
template LinePlaneIntersection<double> intersect<double>(const Line<double>&, const Plane<double>&);
template LinePlaneIntersection<float> intersect<float>(const Line<float>&, const Plane<float>&,
                                                       const IntersectionTolerances<float>&);
template LinePlaneIntersection<double> intersect<double>(const Line<double>&, const Plane<double>&,
                                                         const IntersectionTolerances<double>&);
template RayPlaneIntersection<float> intersect<float>(const Ray<float>&, const Plane<float>&);
template RayPlaneIntersection<double> intersect<double>(const Ray<double>&, const Plane<double>&);
template RayPlaneIntersection<float> intersect<float>(const Ray<float>&, const Plane<float>&,
                                                      const IntersectionTolerances<float>&);
template RayPlaneIntersection<double> intersect<double>(const Ray<double>&, const Plane<double>&,
                                                        const IntersectionTolerances<double>&);
template SegmentPlaneIntersection<float> intersect<float>(const Segment<float>&, const Plane<float>&);
template SegmentPlaneIntersection<double> intersect<double>(const Segment<double>&, const Plane<double>&);
template SegmentPlaneIntersection<float> intersect<float>(const Segment<float>&, const Plane<float>&,
                                                          const IntersectionTolerances<float>&);
template SegmentPlaneIntersection<double> intersect<double>(const Segment<double>&, const Plane<double>&,
                                                            const IntersectionTolerances<double>&);
template PlanePlaneIntersection<float> intersect<float>(const Plane<float>&, const Plane<float>&);
template PlanePlaneIntersection<double> intersect<double>(const Plane<double>&, const Plane<double>&);
template PlanePlaneIntersection<float> intersect<float>(const Plane<float>&, const Plane<float>&,
                                                        const IntersectionTolerances<float>&);
template PlanePlaneIntersection<double> intersect<double>(const Plane<double>&, const Plane<double>&,
                                                          const IntersectionTolerances<double>&);

}  // namespace arnsf::geometry
