// SPDX-License-Identifier: Apache-2.0
//
// Ray and segment intersections with a triangle (TECHNICAL_SPECIFICATION §8.5.6.8, steps T1 to
// T7; ADR-039 for the zero-length segment). The operation order follows the specification; the
// rounding allowances depend on it.

#include <arnsf/geometry/intersection.hpp>

#include "hit_weights.hpp"
#include "intersection_preconditions.hpp"
#include "scaling.hpp"
#include "triangle_deg.hpp"

#include <arnsf/core/assert.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>

namespace arnsf::geometry {
namespace {

using detail::Deg;
using detail::groupExponent;
using detail::pointAt;
using math::Vector3;

template <class T>
inline constexpr T kEpsilon = std::numeric_limits<T>::epsilon();

template <class T>
void checkPreconditions(const Triangle<T>& triangle, const IntersectionTolerances<T>& tolerances) {
    detail::assertValidTolerances(tolerances);
    ARNSF_ASSERT(detail::isWithinMagnitude(triangle.a) && detail::isWithinMagnitude(triangle.b) &&
                 detail::isWithinMagnitude(triangle.c));
}

template <class T>
[[nodiscard]] T largestMagnitude(const Vector3<T>& a, const Vector3<T>& b, const Vector3<T>& c) noexcept {
    return detail::larger(detail::larger(detail::maxAbs(a), detail::maxAbs(b)), detail::maxAbs(c));
}

/// The norm of a vector that is already scaled.
template <class T>
[[nodiscard]] T norm(const Vector3<T>& scaled) noexcept {
    return std::sqrt(detail::dotProduct(scaled, scaled));
}

/// Step T2: the computed unit normal `n̂` and the allowance `A_E = 4ε + 8ε·L̂s²/N̂` (L-plane).
template <class T>
struct Facing {
    Vector3<T> normal{};
    T allowance{};
};

/// Precondition: `deg` is not degenerate.
template <class T>
[[nodiscard]] Facing<T> facingOf(const Deg<T>& deg) noexcept {
    return {{deg.cross.x / deg.norm, deg.cross.y / deg.norm, deg.cross.z / deg.norm},
            T{4} * kEpsilon<T> + T{8} * kEpsilon<T> * deg.longestSquared / deg.norm};
}

/// The height of a point above the plane in its S5 group `{x − a}`: `ĥ_s`, `N̂(x − a)_s` and the
/// exponent.
template <class T>
struct Height {
    T value{};
    T norm{};
    int exponent = 0;
};

template <class T>
[[nodiscard]] Height<T> heightAbove(const Facing<T>& facing, const Vector3<T>& a, const Vector3<T>& x) noexcept {
    const Vector3<T> q = detail::subtracted(x, a);
    const int e = groupExponent(detail::maxAbs(q));
    const Vector3<T> scaled = detail::scaledBy(q, -e);
    return {detail::dotProduct(facing.normal, scaled), norm(scaled), e};
}

/// Step T4: whether the point of `height` lies in the plane within the tolerance.
template <class T>
[[nodiscard]] bool isInPlane(const Facing<T>& facing, const Height<T>& height, T tolerance) noexcept {
    return std::abs(height.value) <= std::scalbn(tolerance, -height.exponent) + facing.allowance * height.norm;
}

/// The scaled edges `b − a`, `c − b`, `a − c` of DEG.
template <class T>
[[nodiscard]] std::array<Vector3<T>, 3> scaledEdges(const Deg<T>& deg) noexcept {
    return {deg.e1, deg.e3, detail::times(deg.e2, T{-1})};
}

/// Step T6 and the weights of a hit: `nullopt` (no intersection) if an edge value
/// `T̂ᵢ = d·(w_{i,s} × g_{i,s})` has the sign opposite to `ŝ`. `direction` is the unit direction of
/// a ray, or the scaled `end − start` of a segment.
template <class T>
[[nodiscard]] std::optional<Barycentric<T>> edgeTests(const Triangle<T>& triangle, const Deg<T>& deg,
                                                      const Vector3<T>& origin, const Vector3<T>& direction,
                                                      T s) noexcept {
    const Vector3<T> wa = detail::subtracted(triangle.a, origin);
    const Vector3<T> wb = detail::subtracted(triangle.b, origin);
    const Vector3<T> wc = detail::subtracted(triangle.c, origin);
    const int e = groupExponent(largestMagnitude(wa, wb, wc));
    const std::array<Vector3<T>, 3> g = scaledEdges(deg);
    const T ab = detail::dotProduct(direction, detail::crossProduct(detail::scaledBy(wa, -e), g[0]));
    const T bc = detail::dotProduct(direction, detail::crossProduct(detail::scaledBy(wb, -e), g[1]));
    const T ca = detail::dotProduct(direction, detail::crossProduct(detail::scaledBy(wc, -e), g[2]));
    const T side = s > T{0} ? T{1} : T{-1};
    if (side * ab < T{0} || side * bc < T{0} || side * ca < T{0}) {
        return std::nullopt;
    }
    return detail::hitWeights(ab, bc, ca);
}

/// A point or vector in the coordinate plane that step T7 projects onto.
template <class T>
struct Planar {
    T p{};
    T q{};
};

/// Drops the coordinate `axis`; the two kept are in cyclic order, so that the signed area of the
/// projected triangle has the sign of that component of `(b − a) × (c − a)`.
template <class T>
[[nodiscard]] Planar<T> projected(const Vector3<T>& v, int axis) noexcept {
    if (axis == 0) {
        return {v.y, v.z};
    }
    if (axis == 1) {
        return {v.z, v.x};
    }
    return {v.x, v.y};
}

/// Step T7: the parameters in `[0, upper]` of the projected line `origin + t·direction` inside the
/// projected closed triangle; `nullopt` if there are none. Infinite bounds are only compared.
template <class T>
[[nodiscard]] std::optional<CoplanarIntersection<T>> clipped(const Triangle<T>& triangle, const Deg<T>& deg,
                                                             const Vector3<T>& origin, const Vector3<T>& direction,
                                                             T upper) noexcept {
    // Ties are broken in the order x, y, z.
    const Vector3<T> size{std::abs(deg.cross.x), std::abs(deg.cross.y), std::abs(deg.cross.z)};
    const int axis = (size.x >= size.y && size.x >= size.z) ? 0 : (size.y >= size.z ? 1 : 2);
    const T component = axis == 0 ? deg.cross.x : (axis == 1 ? deg.cross.y : deg.cross.z);
    const T orientation = component > T{0} ? T{1} : T{-1};

    const std::array<Planar<T>, 3> vertex{projected(triangle.a, axis), projected(triangle.b, axis),
                                          projected(triangle.c, axis)};
    const Planar<T> o = projected(origin, axis);
    const Planar<T> d = projected(direction, axis);

    T low{0};
    T high = upper;
    for (std::size_t i = 0; i < 3; ++i) {
        const Planar<T> from = vertex[i];
        const Planar<T> to = vertex[(i + 1) % 3];
        // The outward unit normal of the edge, from its own scaled normalization.
        const T gp = to.p - from.p;
        const T gq = to.q - from.q;
        const int e = groupExponent(detail::larger(std::abs(gp), std::abs(gq)));
        const T sp = std::scalbn(gp, -e);
        const T sq = std::scalbn(gq, -e);
        const T length = std::sqrt(sp * sp + sq * sq);
        const Planar<T> outward{orientation * (sq / length), -orientation * (sp / length)};

        const T numerator = outward.p * (o.p - from.p) + outward.q * (o.q - from.q);
        const T denominator = outward.p * d.p + outward.q * d.q;
        if (denominator == T{0}) {
            if (numerator > T{0}) {
                return std::nullopt;
            }
            continue;
        }
        const T bound = -numerator / denominator;
        if (denominator < T{0}) {
            low = detail::larger(low, bound);
        } else if (bound < high) {
            high = bound;
        }
    }
    if (!(low <= high)) {
        return std::nullopt;
    }
    if (high == T{0}) {
        high = T{0};  // −0 becomes +0.
    }
    return CoplanarIntersection<T>{low, high};
}

/// The inside test of a zero-length segment (ADR-039): `x − vᵢ` form one group with their own
/// exponent `j_r`, the edges keep the exponent of DEG.
template <class T>
[[nodiscard]] bool isPointInside(const Triangle<T>& triangle, const Deg<T>& deg, const Facing<T>& facing,
                                 const Vector3<T>& x) noexcept {
    const Vector3<T> ra = detail::subtracted(x, triangle.a);
    const Vector3<T> rb = detail::subtracted(x, triangle.b);
    const Vector3<T> rc = detail::subtracted(x, triangle.c);
    const int e = groupExponent(largestMagnitude(ra, rb, rc));
    const std::array<Vector3<T>, 3> g = scaledEdges(deg);
    const Vector3<T>& n = facing.normal;
    return detail::dotProduct(n, detail::crossProduct(g[0], detail::scaledBy(ra, -e))) >= T{0} &&
           detail::dotProduct(n, detail::crossProduct(g[1], detail::scaledBy(rb, -e))) >= T{0} &&
           detail::dotProduct(n, detail::crossProduct(g[2], detail::scaledBy(rc, -e))) >= T{0};
}

}  // namespace

template <class T>
RayTriangleIntersection<T> intersect(const Ray<T>& ray, const Triangle<T>& triangle,
                                     const IntersectionTolerances<T>& tolerances) {
    checkPreconditions(triangle, tolerances);
    const Vector3<T> o = ray.origin();
    const Vector3<T> d = ray.direction();
    ARNSF_ASSERT(detail::isWithinMagnitude(o));

    // T1 to T3.
    const Deg<T> deg = detail::evaluateDeg(triangle, tolerances.degeneracy);
    if (deg.degenerate) {
        return DegenerateTriangle{};
    }
    const Facing<T> facing = facingOf(deg);
    const T s = detail::dotProduct(facing.normal, d);
    const Height<T> h = heightAbove(facing, triangle.a, o);

    if (std::abs(s) <= tolerances.angular + facing.allowance) {
        // T4 and T7.
        if (!isInPlane(facing, h, tolerances.distance)) {
            return ParallelWithinTolerance{};
        }
        // T_max bounds the distance from the origin to any point of the triangle: the edges here
        // are b − a and c − a.
        const T reach =
            std::scalbn(h.norm, h.exponent) + std::scalbn(detail::larger(norm(deg.e1), norm(deg.e2)), deg.k);
        const std::optional<CoplanarIntersection<T>> interval =
            clipped(triangle, deg, o, d, reach * (T{1} + T{8} * kEpsilon<T>));
        if (!interval) {
            return NoIntersection{};
        }
        return *interval;
    }

    // T5.
    if ((h.value > T{0} && s > T{0}) || (h.value < T{0} && s < T{0})) {
        return NoIntersection{};
    }
    // T6.
    const std::optional<Barycentric<T>> weights = edgeTests(triangle, deg, o, d, s);
    if (!weights) {
        return NoIntersection{};
    }
    const T t = h.value == T{0} ? T{0} : std::scalbn(-h.value / s, h.exponent);
    return TriangleHit<T>{t, pointAt(o, d, t), *weights};
}

template <class T>
SegmentTriangleIntersection<T> intersect(const Segment<T>& segment, const Triangle<T>& triangle,
                                         const IntersectionTolerances<T>& tolerances) {
    checkPreconditions(triangle, tolerances);
    const Vector3<T> start = segment.start;
    const Vector3<T> end = segment.end;
    ARNSF_ASSERT(detail::isWithinMagnitude(start) && detail::isWithinMagnitude(end));

    const Deg<T> deg = detail::evaluateDeg(triangle, tolerances.degeneracy);
    if (deg.degenerate) {
        return DegenerateTriangle{};
    }
    const Facing<T> facing = facingOf(deg);

    // A zero-length segment is a point.
    if (start.x == end.x && start.y == end.y && start.z == end.z) {
        const Height<T> h = heightAbove(facing, triangle.a, start);
        if (!isInPlane(facing, h, tolerances.distance) || !isPointInside(triangle, deg, facing, start)) {
            return NoIntersection{};
        }
        return CoplanarIntersection<T>{T{0}, T{1}};
    }

    // T3, with the direction scaled.
    const Vector3<T> axis = detail::subtracted(end, start);
    const Vector3<T> scaledAxis = detail::scaledBy(axis, -groupExponent(detail::maxAbs(axis)));
    const T s = detail::dotProduct(facing.normal, scaledAxis);

    if (std::abs(s) <= (tolerances.angular + facing.allowance) * norm(scaledAxis)) {
        // T4 and T7.
        if (!isInPlane(facing, heightAbove(facing, triangle.a, start), tolerances.distance)) {
            return ParallelWithinTolerance{};
        }
        const std::optional<CoplanarIntersection<T>> interval = clipped(triangle, deg, start, axis, T{1});
        if (!interval) {
            return NoIntersection{};
        }
        return *interval;
    }

    // T5: the endpoint sides, each in its own group (ADR-040).
    const Height<T> atStart = heightAbove(facing, triangle.a, start);
    const Height<T> atEnd = heightAbove(facing, triangle.a, end);
    if ((atStart.value > T{0} && atEnd.value > T{0}) || (atStart.value < T{0} && atEnd.value < T{0})) {
        return NoIntersection{};
    }
    // T6.
    const std::optional<Barycentric<T>> weights = edgeTests(triangle, deg, start, scaledAxis, s);
    if (!weights) {
        return NoIntersection{};
    }
    const T t = detail::segmentParameter(atStart.value, atStart.exponent, atEnd.value, atEnd.exponent);
    return TriangleHit<T>{t, pointAt(start, axis, t), *weights};
}

template <class T>
RayTriangleIntersection<T> intersect(const Ray<T>& ray, const Triangle<T>& triangle) {
    return intersect(ray, triangle, IntersectionTolerances<T>{});
}

template <class T>
SegmentTriangleIntersection<T> intersect(const Segment<T>& segment, const Triangle<T>& triangle) {
    return intersect(segment, triangle, IntersectionTolerances<T>{});
}

template RayTriangleIntersection<float> intersect<float>(const Ray<float>&, const Triangle<float>&);
template RayTriangleIntersection<double> intersect<double>(const Ray<double>&, const Triangle<double>&);
template RayTriangleIntersection<float> intersect<float>(const Ray<float>&, const Triangle<float>&,
                                                         const IntersectionTolerances<float>&);
template RayTriangleIntersection<double> intersect<double>(const Ray<double>&, const Triangle<double>&,
                                                           const IntersectionTolerances<double>&);
template SegmentTriangleIntersection<float> intersect<float>(const Segment<float>&, const Triangle<float>&);
template SegmentTriangleIntersection<double> intersect<double>(const Segment<double>&, const Triangle<double>&);
template SegmentTriangleIntersection<float> intersect<float>(const Segment<float>&, const Triangle<float>&,
                                                             const IntersectionTolerances<float>&);
template SegmentTriangleIntersection<double> intersect<double>(const Segment<double>&, const Triangle<double>&,
                                                               const IntersectionTolerances<double>&);

}  // namespace arnsf::geometry
