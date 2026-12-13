// SPDX-License-Identifier: Apache-2.0
//
// Procedure DEG, the triangle normal and the triangle point queries (TECHNICAL_SPECIFICATION
// §8.5.5.1, §8.5.6.6, Lemmas U and B).

#include <arnsf/geometry/triangle.hpp>

#include "scaling.hpp"

#include <arnsf/core/assert.hpp>

#include <cmath>
#include <limits>
#include <optional>

namespace arnsf::geometry {
namespace {

/// The values of DEG: the edges `b − a`, `c − a`, `c − b` scaled with the exponent `k`, their cross
/// product `Ĉs`, its norm `N̂` and whether the triangle is degenerate. `halved` tells that the
/// vertices were halved in step 1. The edges, `cross`, `norm` and `k` are zero in the zero branch.
template <class T>
struct Deg {
    math::Vector3<T> e1{};
    math::Vector3<T> e2{};
    math::Vector3<T> e3{};
    math::Vector3<T> cross{};
    T norm{};
    int k = 0;
    bool halved = false;
    bool degenerate = true;
};

template <class T>
[[nodiscard]] Deg<T> evaluateDeg(const Triangle<T>& triangle, T degeneracy) {
    ARNSF_ASSERT_EXPENSIVE(isValid(triangle));
    ARNSF_ASSERT(degeneracy >= T{0} && degeneracy <= T{1});

    // Step 1: edges; halved vertices if a difference overflows.
    math::Vector3<T> a = triangle.a;
    math::Vector3<T> b = triangle.b;
    math::Vector3<T> c = triangle.c;
    math::Vector3<T> e1 = detail::subtracted(b, a);
    math::Vector3<T> e2 = detail::subtracted(c, a);
    math::Vector3<T> e3 = detail::subtracted(c, b);
    Deg<T> result;
    if (!detail::allFinite(e1) || !detail::allFinite(e2) || !detail::allFinite(e3)) {
        result.halved = true;
        a = detail::times(a, T(0.5));
        b = detail::times(b, T(0.5));
        c = detail::times(c, T(0.5));
        e1 = detail::subtracted(b, a);
        e2 = detail::subtracted(c, a);
        e3 = detail::subtracted(c, b);
    }
    // Reached only by non-finite input with expensive assertions disabled. Without this check a
    // NaN that `larger` drops reaches a norm, where negating ilogb(NaN) can overflow an int
    // (§8.5.6.0: unspecified result, never UB).
    if (!detail::allFinite(e1) || !detail::allFinite(e2) || !detail::allFinite(e3)) {
        return result;
    }

    // Step 2: one exponent for the three edges.
    const T m = detail::larger(detail::larger(detail::maxAbs(e1), detail::maxAbs(e2)), detail::maxAbs(e3));
    if (m == T{0}) {
        return result;
    }
    const int k = std::ilogb(m);
    e1 = detail::scaledBy(e1, -k);
    e2 = detail::scaledBy(e2, -k);
    e3 = detail::scaledBy(e3, -k);

    // Steps 3 and 4.
    result.e1 = e1;
    result.e2 = e2;
    result.e3 = e3;
    result.k = k;
    result.cross = detail::crossProduct(e1, e2);
    result.norm = detail::scaledNorm(result.cross);
    const T longest = detail::larger(detail::larger(detail::dotProduct(e1, e1), detail::dotProduct(e2, e2)),
                                     detail::dotProduct(e3, e3));
    constexpr T kEps = std::numeric_limits<T>::epsilon();
    result.degenerate = result.norm <= (degeneracy + T{4} * kEps) * longest;
    return result;
}

/// A candidate of `closestPoint`: a point, its weights and its distance to `p`.
template <class T>
struct Candidate {
    math::Vector3<T> point{};
    Barycentric<T> barycentric{};
    T distance{};
};

/// The result of `closestPoint` in the coordinates it was computed in: the true values are
/// `factor` times the point and the distance.
template <class T>
struct Closest {
    Candidate<T> best{};
    T factor = T{1};
};

/// `value` limited to the range of `first` and `second`. A point of an edge or face is inside the
/// range of its vertices in exact arithmetic; this keeps rounding from leaving it, so that the
/// point stays finite.
template <class T>
[[nodiscard]] T limited(T value, T first, T second) noexcept {
    const T low = second < first ? second : first;
    const T high = detail::larger(first, second);
    return value < low ? low : (high < value ? high : value);
}

template <class T>
[[nodiscard]] math::Vector3<T> limited(const math::Vector3<T>& v, const math::Vector3<T>& first,
                                       const math::Vector3<T>& second) noexcept {
    return {limited(v.x, first.x, second.x), limited(v.y, first.y, second.y), limited(v.z, first.z, second.z)};
}

/// The closest point of an edge: the parameter `t ∈ [0, 1]` of `start + t·(end − start)` and the
/// point. The edge and `p − start` are scaled separately, so that no product overflows or
/// underflows to a wrong sign or a zero divisor.
template <class T>
struct EdgePoint {
    math::Vector3<T> point{};
    T t{};
};

template <class T>
[[nodiscard]] EdgePoint<T> closestOnEdge(const math::Vector3<T>& start, const math::Vector3<T>& end,
                                         const math::Vector3<T>& p) noexcept {
    const math::Vector3<T> axis = detail::subtracted(end, start);
    const math::Vector3<T> offset = detail::subtracted(p, start);
    const T axisMax = detail::maxAbs(axis);
    const T offsetMax = detail::maxAbs(offset);
    if (axisMax == T{0} || offsetMax == T{0}) {
        return {start, T{0}};
    }
    const int axisExponent = std::ilogb(axisMax);
    const int offsetExponent = std::ilogb(offsetMax);
    const math::Vector3<T> axisScaled = detail::scaledBy(axis, -axisExponent);
    const math::Vector3<T> offsetScaled = detail::scaledBy(offset, -offsetExponent);
    const T projection = detail::dotProduct(offsetScaled, axisScaled);
    if (projection <= T{0}) {
        return {start, T{0}};
    }
    // The divisor is at least 1: the largest component of the scaled axis is in [1, 2).
    const T t = std::scalbn(projection / detail::dotProduct(axisScaled, axisScaled), offsetExponent - axisExponent);
    if (t >= T{1}) {
        return {end, T{1}};
    }
    if (t == T{0}) {
        return {start, T{0}};
    }
    const math::Vector3<T> along = detail::times(axis, t);
    const math::Vector3<T> point{start.x + along.x, start.y + along.y, start.z + along.z};
    return {limited(point, start, end), t};
}

/// The face candidate, if the computed projection of `p` lies inside all three edges (a computed
/// zero counts as inside). The weights are ratios of the three edge functions; no normal is
/// normalized. Precondition: `deg` belongs to `tri`, and the differences of the coordinates of
/// `tri` and `p` are finite (so `deg.halved` is false). A zero cross product gives no candidate.
template <class T>
[[nodiscard]] std::optional<Candidate<T>> faceCandidate(const Triangle<T>& tri, const Deg<T>& deg,
                                                        const math::Vector3<T>& p) noexcept {
    math::Vector3<T> ra = detail::subtracted(p, tri.a);
    math::Vector3<T> rb = detail::subtracted(p, tri.b);
    math::Vector3<T> rc = detail::subtracted(p, tri.c);
    const T m = detail::larger(detail::larger(detail::maxAbs(ra), detail::maxAbs(rb)), detail::maxAbs(rc));
    if (m == T{0}) {
        return std::nullopt;
    }
    const int j = std::ilogb(m);
    ra = detail::scaledBy(ra, -j);
    rb = detail::scaledBy(rb, -j);
    rc = detail::scaledBy(rc, -j);

    // Edge functions of bc, ca, ab: the weights of a, b, c up to a common positive factor.
    const T fa = detail::dotProduct(deg.cross, detail::crossProduct(deg.e3, rb));
    const T fb = detail::dotProduct(deg.cross, detail::crossProduct(detail::times(deg.e2, T{-1}), rc));
    const T fc = detail::dotProduct(deg.cross, detail::crossProduct(deg.e1, ra));
    if (!(fa >= T{0} && fb >= T{0} && fc >= T{0})) {
        return std::nullopt;
    }
    const T sum = fa + fb + fc;
    if (!(sum > T{0})) {
        return std::nullopt;
    }
    // A computed −0 passes the test above; the weight returned for it is +0.
    const auto weight = [sum](T f) { return f > T{0} ? f / sum : T{0}; };
    Candidate<T> face;
    face.barycentric = {weight(fa), weight(fb), weight(fc)};

    const math::Vector3<T> alongB = detail::times(detail::subtracted(tri.b, tri.a), face.barycentric.v);
    const math::Vector3<T> alongC = detail::times(detail::subtracted(tri.c, tri.a), face.barycentric.w);
    const math::Vector3<T> point{tri.a.x + alongB.x + alongC.x, tri.a.y + alongB.y + alongC.y,
                                 tri.a.z + alongB.z + alongC.z};
    face.point = {limited(point.x, tri.a.x, limited(point.x, tri.b.x, tri.c.x)),
                  limited(point.y, tri.a.y, limited(point.y, tri.b.y, tri.c.y)),
                  limited(point.z, tri.a.z, limited(point.z, tri.b.z, tri.c.z))};
    face.distance = detail::scaledNorm(detail::subtracted(p, face.point));
    return face;
}

template <class T>
[[nodiscard]] Closest<T> evaluateClosest(const Triangle<T>& triangle, const math::Vector3<T>& p) {
    ARNSF_ASSERT_EXPENSIVE(isValid(triangle));
    ARNSF_ASSERT_EXPENSIVE(math::isFinite(p));
    // Reached only with expensive assertions disabled; keeps ilogb away from NaN (§8.5.6.0).
    if (!detail::allFinite(triangle.a) || !detail::allFinite(triangle.b) || !detail::allFinite(triangle.c) ||
        !detail::allFinite(p)) {
        return {};
    }

    // With coordinates up to a quarter of the largest finite value every difference and every
    // distance is finite; larger inputs are computed in quarters.
    Closest<T> result;
    Triangle<T> tri = triangle;
    math::Vector3<T> q = p;
    const T m = detail::larger(detail::larger(detail::maxAbs(tri.a), detail::maxAbs(tri.b)),
                               detail::larger(detail::maxAbs(tri.c), detail::maxAbs(q)));
    if (m > std::numeric_limits<T>::max() / T{4}) {
        result.factor = T{4};
        tri = {detail::times(tri.a, T(0.25)), detail::times(tri.b, T(0.25)), detail::times(tri.c, T(0.25))};
        q = detail::times(q, T(0.25));
    }

    const EdgePoint<T> ab = closestOnEdge(tri.a, tri.b, q);
    const EdgePoint<T> bc = closestOnEdge(tri.b, tri.c, q);
    const EdgePoint<T> ca = closestOnEdge(tri.c, tri.a, q);
    const auto distanceTo = [&q](const math::Vector3<T>& point) {
        return detail::scaledNorm(detail::subtracted(q, point));
    };
    Candidate<T> edge{ab.point, {T{1} - ab.t, ab.t, T{0}}, distanceTo(ab.point)};
    if (const T d = distanceTo(bc.point); d < edge.distance) {
        edge = {bc.point, {T{0}, T{1} - bc.t, bc.t}, d};
    }
    if (const T d = distanceTo(ca.point); d < edge.distance) {
        edge = {ca.point, {ca.t, T{0}, T{1} - ca.t}, d};
    }
    result.best = edge;

    // Degeneracy is that of the input triangle; in the quartered case the rounding of subnormal
    // components could change it.
    const Deg<T> deg = evaluateDeg(tri, T{0});
    const bool degenerate = result.factor == T{1} ? deg.degenerate : evaluateDeg(triangle, T{0}).degenerate;
    if (!degenerate) {
        const std::optional<Candidate<T>> face = faceCandidate(tri, deg, q);
        if (face && !(edge.distance < face->distance)) {
            result.best = *face;
        }
    }
    return result;
}

}  // namespace

template <class T>
bool isDegenerate(const Triangle<T>& triangle, T degeneracy) {
    return evaluateDeg(triangle, degeneracy).degenerate;
}

template <class T>
std::optional<math::Vector3<T>> tryNormal(const Triangle<T>& triangle, T degeneracy) {
    const Deg<T> deg = evaluateDeg(triangle, degeneracy);
    if (deg.degenerate) {
        return std::nullopt;
    }
    return math::Vector3<T>{deg.cross.x / deg.norm, deg.cross.y / deg.norm, deg.cross.z / deg.norm};
}

template <class T>
TriangleClosestPoint<T> closestPoint(const Triangle<T>& triangle, const math::Vector3<T>& p) {
    const Closest<T> closest = evaluateClosest(triangle, p);
    return {detail::times(closest.best.point, closest.factor), closest.best.barycentric};
}

template <class T>
T distance(const Triangle<T>& triangle, const math::Vector3<T>& p) {
    const Closest<T> closest = evaluateClosest(triangle, p);
    return closest.best.distance * closest.factor;
}

template <class T>
std::optional<Barycentric<T>> tryBarycentric(const Triangle<T>& triangle, const math::Vector3<T>& p, T degeneracy) {
    ARNSF_ASSERT_EXPENSIVE(math::isFinite(p));
    // Step 1.
    const Deg<T> deg = evaluateDeg(triangle, degeneracy);
    if (deg.degenerate) {
        return std::nullopt;
    }
    // Step 2, with the exponent of the edges. Where DEG halved the vertices (a coordinate beyond
    // half the largest finite value), the point is halved too, so that both use one frame.
    const T half = deg.halved ? T(0.5) : T{1};
    const math::Vector3<T> x = detail::times(p, half);
    const math::Vector3<T> ra = detail::scaledBy(detail::subtracted(x, detail::times(triangle.a, half)), -deg.k);
    const math::Vector3<T> rb = detail::scaledBy(detail::subtracted(x, detail::times(triangle.b, half)), -deg.k);
    const math::Vector3<T> rc = detail::scaledBy(detail::subtracted(x, detail::times(triangle.c, half)), -deg.k);

    // Steps 3 and 4: the edges b − a, c − b, a − c, whose opposite vertices are c, a, b.
    const math::Vector3<T> n{deg.cross.x / deg.norm, deg.cross.y / deg.norm, deg.cross.z / deg.norm};
    const T f1 = detail::dotProduct(n, detail::crossProduct(deg.e1, ra));
    const T f2 = detail::dotProduct(n, detail::crossProduct(deg.e3, rb));
    const T f3 = detail::dotProduct(n, detail::crossProduct(detail::times(deg.e2, T{-1}), rc));
    const Barycentric<T> weights{f2 / deg.norm, f3 / deg.norm, f1 / deg.norm};

    // Step 5: a non-finite intermediate makes a weight non-finite.
    if (!std::isfinite(weights.u) || !std::isfinite(weights.v) || !std::isfinite(weights.w)) {
        return std::nullopt;
    }
    return weights;
}

template TriangleClosestPoint<float> closestPoint<float>(const Triangle<float>&, const math::Vector3<float>&);
template TriangleClosestPoint<double> closestPoint<double>(const Triangle<double>&, const math::Vector3<double>&);
template float distance<float>(const Triangle<float>&, const math::Vector3<float>&);
template double distance<double>(const Triangle<double>&, const math::Vector3<double>&);
template std::optional<Barycentric<float>> tryBarycentric<float>(const Triangle<float>&, const math::Vector3<float>&,
                                                                 float);
template std::optional<Barycentric<double>> tryBarycentric<double>(const Triangle<double>&,
                                                                   const math::Vector3<double>&, double);

template bool isDegenerate<float>(const Triangle<float>&, float);
template bool isDegenerate<double>(const Triangle<double>&, double);
template std::optional<math::Vector3<float>> tryNormal<float>(const Triangle<float>&, float);
template std::optional<math::Vector3<double>> tryNormal<double>(const Triangle<double>&, double);

}  // namespace arnsf::geometry
