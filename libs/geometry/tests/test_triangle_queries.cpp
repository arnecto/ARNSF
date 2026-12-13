// SPDX-License-Identifier: Apache-2.0
//
// closestPoint, distance, tryBarycentric and flipped of Triangle (TECHNICAL_SPECIFICATION
// §8.5.5.1, §8.5.5.2, §8.5.5.5, §8.5.6.6; test Bary-far of §8.5.7). Also part of the contraction
// build (test FP2).
//
// The accuracy of closestPoint and distance is UNVERIFIED (ADR-035): the tolerances used for
// them below are estimates for these inputs, sanity checks and not bounds. The tolerance of the
// tryBarycentric comparison is the bound of Lemma B.

#include <arnsf/geometry/triangle.hpp>

#include <arnsf_test/exact.hpp>
#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <limits>
#include <optional>

using namespace arnsf::geometry;
using arnsf::math::Vector3;
using arnsf_test::exact;
using arnsf_test::Rational;

static_assert(!noexcept(closestPoint(Triangled{}, Vector3<double>{})));
static_assert(!noexcept(distance(Triangled{}, Vector3<double>{})));
static_assert(!noexcept(tryBarycentric(Triangled{}, Vector3<double>{})));
static_assert(!noexcept(flipped(Triangled{})));

namespace {

struct ExactVector {
    Rational x, y, z;
};

template <class T>
ExactVector exactVector(const Vector3<T>& v) {
    return {exact(v.x), exact(v.y), exact(v.z)};
}

ExactVector difference(const ExactVector& a, const ExactVector& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

Rational dotExact(const ExactVector& a, const ExactVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

ExactVector crossExact(const ExactVector& a, const ExactVector& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

/// Exact squared distance from `p` to the segment.
Rational segmentDistanceSquared(const ExactVector& start, const ExactVector& end, const ExactVector& p) {
    const ExactVector axis = difference(end, start);
    const ExactVector offset = difference(p, start);
    const Rational lengthSquared = dotExact(axis, axis);
    Rational t{0};
    if (lengthSquared.sign() > 0) {
        t = dotExact(offset, axis) / lengthSquared;
        t = t < Rational{0} ? Rational{0} : (t > Rational{1} ? Rational{1} : t);
    }
    const ExactVector rest{offset.x - axis.x * t, offset.y - axis.y * t, offset.z - axis.z * t};
    return dotExact(rest, rest);
}

Rational smaller(const Rational& a, const Rational& b) {
    return b < a ? b : a;
}

template <class T>
Rational edgeDistanceSquared(const Triangle<T>& t, const ExactVector& p) {
    const ExactVector a = exactVector(t.a);
    const ExactVector b = exactVector(t.b);
    const ExactVector c = exactVector(t.c);
    return smaller(smaller(segmentDistanceSquared(a, b, p), segmentDistanceSquared(b, c, p)),
                   segmentDistanceSquared(c, a, p));
}

/// Exact squared distance from `p` to the closed triangle.
template <class T>
Rational triangleDistanceSquared(const Triangle<T>& t, const ExactVector& p) {
    const ExactVector a = exactVector(t.a);
    const ExactVector b = exactVector(t.b);
    const ExactVector c = exactVector(t.c);
    const ExactVector cross = crossExact(difference(b, a), difference(c, a));
    const Rational crossSquared = dotExact(cross, cross);
    Rational best = edgeDistanceSquared(t, p);
    if (crossSquared.sign() > 0 && dotExact(cross, crossExact(difference(b, a), difference(p, a))).sign() >= 0 &&
        dotExact(cross, crossExact(difference(c, b), difference(p, b))).sign() >= 0 &&
        dotExact(cross, crossExact(difference(a, c), difference(p, c))).sign() >= 0) {
        const Rational height = dotExact(cross, difference(p, a));
        best = smaller(best, height * height / crossSquared);
    }
    return best;
}

template <class T>
void checkWeights(const Barycentric<T>& w, T tolerance) {
    for (const T weight : {w.u, w.v, w.w}) {
        REQUIRE(weight >= T{0});
        REQUIRE_FALSE(std::signbit(weight));
        REQUIRE(weight <= T{1});
    }
    REQUIRE(std::abs((w.u + w.v + w.w) - T{1}) <= tolerance);
}

template <class T>
void checkResult(const TriangleClosestPoint<T>& result, const Vector3<T>& point, const Barycentric<T>& weights) {
    REQUIRE(result.point == point);
    REQUIRE(result.barycentric.u == weights.u);
    REQUIRE(result.barycentric.v == weights.v);
    REQUIRE(result.barycentric.w == weights.w);
}

/// Sanity checks of `closestPoint` and `distance` against exact arithmetic. `tolerance` is an
/// estimate of the absolute rounding error of a position or length. `wellShaped` additionally
/// requires the distance to be close to the true minimum; a thin triangle is only required to be
/// no farther than its nearest edge.
template <class T>
void checkAgainstOracle(const Triangle<T>& t, const Vector3<T>& p, T tolerance, bool wellShaped) {
    const TriangleClosestPoint<T> result = closestPoint(t, p);
    const Rational allowed = exact(tolerance);
    checkWeights(result.barycentric, arnsf_test::epsilons(T{8}));

    // The point is on the triangle up to rounding and matches its weights.
    REQUIRE(triangleDistanceSquared(t, exactVector(result.point)) <= allowed * allowed);
    const Barycentric<T>& w = result.barycentric;
    const Vector3<T> combined = t.a * w.u + t.b * w.v + t.c * w.w;
    REQUIRE(arnsf::math::length(combined - result.point) <= tolerance);

    const T measured = distance(t, p);
    REQUIRE(std::abs(measured - arnsf::math::length(p - result.point)) <= tolerance);

    const ExactVector exactP = exactVector(p);
    const Rational high = exact(measured) + allowed;
    REQUIRE(high * high >= triangleDistanceSquared(t, exactP));
    const Rational reference = wellShaped ? triangleDistanceSquared(t, exactP) : edgeDistanceSquared(t, exactP);
    const Rational low = exact(measured) - allowed;
    if (low.sign() > 0) {
        REQUIRE(low * low <= reference);
    }
}

template <class T>
Triangle<T> rightTriangle() {
    return {{T{0}, T{0}, T{0}}, {T{4}, T{0}, T{0}}, {T{0}, T{4}, T{0}}};
}

}  // namespace

TEMPLATE_TEST_CASE("closestPoint(Triangle): face, edge and vertex regions", "[geometry]", float, double) {
    using T = TestType;
    const Triangle<T> t = rightTriangle<T>();
    const T o{0};
    const T h = T(0.5);
    const T q = T(0.25);

    // Face, from above and below.
    checkResult(closestPoint(t, {T{1}, T{1}, T{5}}), {T{1}, T{1}, o}, {h, q, q});
    checkResult(closestPoint(t, {T{1}, T{1}, T{-5}}), {T{1}, T{1}, o}, {h, q, q});
    REQUIRE(distance(t, {T{1}, T{1}, T{5}}) == T{5});
    // Vertices.
    checkResult(closestPoint(t, {T{-1}, T{-1}, T{2}}), t.a, {T{1}, o, o});
    checkResult(closestPoint(t, {T{6}, T{-1}, o}), t.b, {o, T{1}, o});
    checkResult(closestPoint(t, {T{-1}, T{6}, o}), t.c, {o, o, T{1}});
    // Edges ab, bc, ca.
    checkResult(closestPoint(t, {T{2}, T{-3}, o}), {T{2}, o, o}, {h, h, o});
    checkResult(closestPoint(t, {T{3}, T{3}, o}), {T{2}, T{2}, o}, {o, h, h});
    checkResult(closestPoint(t, {T{-2}, T{1}, o}), {o, T{1}, o}, {T(0.75), o, q});
    REQUIRE(distance(t, {T{2}, T{-3}, T{4}}) == T{5});
}

TEMPLATE_TEST_CASE("closestPoint(Triangle): points of the triangle are their own closest points", "[geometry]", float,
                   double) {
    using T = TestType;
    const Triangle<T> t = rightTriangle<T>();
    const T o{0};
    const T h = T(0.5);
    for (const Vector3<T>& p : {t.a, t.b, t.c}) {
        REQUIRE(closestPoint(t, p).point == p);
        REQUIRE(distance(t, p) == o);
    }
    checkResult(closestPoint(t, {T{2}, o, o}), {T{2}, o, o}, {h, h, o});
    checkResult(closestPoint(t, {T{2}, T{2}, o}), {T{2}, T{2}, o}, {o, h, h});
    checkResult(closestPoint(t, {o, T{2}, o}), {o, T{2}, o}, {h, o, h});
    checkResult(closestPoint(t, {T{1}, T{2}, o}), {T{1}, T{2}, o}, {T(0.25), T(0.25), h});
    REQUIRE(distance(t, {T{1}, T{2}, o}) == o);
}

TEMPLATE_TEST_CASE("closestPoint(Triangle): coincident vertices", "[geometry]", float, double) {
    using T = TestType;
    const T o{0};
    const T h = T(0.5);
    const Vector3<T> a{T{1}, T{1}, T{1}};
    const Vector3<T> b{T{3}, T{1}, T{1}};
    const Vector3<T> p{T{2}, T{5}, T{1}};
    const Vector3<T> middle{T{2}, T{1}, T{1}};

    checkResult(closestPoint(Triangle<T>{a, a, a}, p), a, {T{1}, o, o});
    // The first edge, in the order ab, bc, ca, that holds the point gives the weights.
    checkResult(closestPoint(Triangle<T>{a, a, b}, p), middle, {o, h, h});  // bc
    checkResult(closestPoint(Triangle<T>{a, b, a}, p), middle, {h, h, o});  // ab, not ca
    checkResult(closestPoint(Triangle<T>{a, b, b}, p), middle, {h, h, o});  // ab, not bc
    REQUIRE(distance(Triangle<T>{a, b, b}, p) == T{4});
}

TEMPLATE_TEST_CASE("closestPoint(Triangle): collinear vertices and ties between edges", "[geometry]", float, double) {
    using T = TestType;
    const T o{0};
    // ab covers [0, 2], c is inside it: ab and ca both contain (0.5, 0, 0) and ab comes first.
    const Triangle<T> inside{{o, o, o}, {T{2}, o, o}, {T{1}, o, o}};
    REQUIRE(isDegenerate(inside));
    checkResult(closestPoint(inside, {T(0.5), T{1}, o}), {T(0.5), o, o}, {T(0.75), T(0.25), o});
    // ab = [0, 1], bc = [0, 2], ca = [1, 2]: bc and ca tie at (1.5, 0, 0), strictly closer than ab.
    const Triangle<T> outer{{T{1}, o, o}, {o, o, o}, {T{2}, o, o}};
    checkResult(closestPoint(outer, {T(1.5), T{1}, o}), {T(1.5), o, o}, {o, T(0.25), T(0.75)});
    // Far along the line.
    checkResult(closestPoint(outer, {T{10}, o, o}), {T{2}, o, o}, {o, o, T{1}});
}

TEMPLATE_TEST_CASE("closestPoint(Triangle): very thin triangles stay on the triangle", "[geometry]", float, double) {
    using T = TestType;
    const int digits = std::numeric_limits<T>::digits;
    // Heights from well above to below the DEG threshold.
    for (int exponent = -digits + 12; exponent >= -digits - 4; --exponent) {
        const T height = std::scalbn(T{1}, exponent);
        const Triangle<T> t{{T{0}, T{0}, T{0}}, {T{1}, T{0}, T{0}}, {T(0.5), height, T{0}}};
        for (const Vector3<T>& p : {Vector3<T>{T(0.5), height / T{2}, T{1}}, Vector3<T>{T(0.25), T{-1}, T{0}},
                                    Vector3<T>{T(0.75), T{1}, T{0}}, Vector3<T>{T{3}, height, T{0}}}) {
            checkAgainstOracle(t, p, arnsf_test::epsilons(T{32}), false);
        }
        // Tilted, so that the normal is not an axis.
        const Triangle<T> tilted{{T{1}, T{1}, T{1}}, {T{2}, T{2}, T{2}}, {T(1.5) + height, T(1.5) - height, T(1.5)}};
        checkAgainstOracle(tilted, {T{1}, T{2}, T{3}}, arnsf_test::epsilons(T{64}), false);
        checkAgainstOracle(tilted, {T(1.5), T(1.5), T(1.5)}, arnsf_test::epsilons(T{64}), false);
    }
}

TEMPLATE_TEST_CASE("closestPoint(Triangle): random inputs against exact arithmetic", "[geometry]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(0x4001);
    for (int i = 0; i < 300; ++i) {
        const Triangle<T> t{arnsf_test::randomVector<T>(rng, 4.0), arnsf_test::randomVector<T>(rng, 4.0),
                            arnsf_test::randomVector<T>(rng, 4.0)};
        const Vector3<T> p = arnsf_test::randomVector<T>(rng, i % 2 == 0 ? 4.0 : 16.0);
        const Vector3<T> cross = arnsf::math::cross(t.b - t.a, t.c - t.a);
        // The estimate 256 ε assumes a shape ratio well away from zero.
        const bool wellShaped = arnsf::math::length(cross) > T{1};
        checkAgainstOracle(t, p, arnsf_test::epsilons(T{256}), wellShaped);
        // Nearly collinear.
        const Triangle<T> thin{t.a, t.b,
                               t.a + (t.b - t.a) * T(rng.uniform(-1.0, 2.0)) +
                                   arnsf_test::randomVector<T>(rng, 1.0) * arnsf_test::epsilons(T{64})};
        checkAgainstOracle(thin, p, arnsf_test::epsilons(T{256}), false);
    }
}

TEMPLATE_TEST_CASE("closestPoint(Triangle): far points", "[geometry]", float, double) {
    using T = TestType;
    const T o{0};
    const T far = T(1e30);
    const Triangle<T> t = rightTriangle<T>();
    // Far above the face: the face candidate ties with the edges in computed distance and is kept.
    checkResult(closestPoint(t, {T{1}, T{1}, far}), {T{1}, T{1}, o}, {T(0.5), T(0.25), T(0.25)});
    REQUIRE(distance(t, {T{1}, T{1}, far}) == far);
    // Far beyond the vertex c: every computed distance rounds to the same value, so the order
    // decides, not the true distance (a documented limitation).
    checkResult(closestPoint(t, {o, far, o}), t.a, {T{1}, o, o});
    REQUIRE(distance(t, {o, far, o}) == far);
}

TEMPLATE_TEST_CASE("closestPoint(Triangle): the ends of the finite range", "[geometry]", float, double) {
    using T = TestType;
    const T o{0};
    const T h = T(0.5);
    const T big = std::numeric_limits<T>::max();
    const Triangle<T> wide{{-big, o, o}, {big, o, o}, {o, big, o}};
    checkResult(closestPoint(wide, {o, -big, o}), {o, o, o}, {h, h, o});
    REQUIRE(distance(wide, {o, -big, o}) == big);
    checkResult(closestPoint(wide, {o, -big, big}), {o, o, o}, {h, h, o});
    REQUIRE(distance(wide, {o, -big, big}) == std::numeric_limits<T>::infinity());
    // At a vertex. The other two weights are not compared with 0: a fused edge function can give the
    // face candidate a tiny positive weight there.
    const TriangleClosestPoint<T> vertex = closestPoint(wide, wide.c);
    REQUIRE(vertex.point == wide.c);
    REQUIRE(vertex.barycentric.w == T{1});
    REQUIRE(vertex.barycentric.u <= arnsf_test::epsilons(T{1}));
    REQUIRE(vertex.barycentric.v <= arnsf_test::epsilons(T{1}));
    // Inside the face, computed in quarters.
    const TriangleClosestPoint<T> inside = closestPoint(wide, {o, big / T{2}, big});
    checkWeights(inside.barycentric, arnsf_test::epsilons(T{8}));
    REQUIRE(std::abs(inside.barycentric.u - T(0.25)) <= arnsf_test::epsilons(T{8}));
    REQUIRE(std::abs(inside.barycentric.v - T(0.25)) <= arnsf_test::epsilons(T{8}));
    REQUIRE(std::abs(inside.point.x) / big <= arnsf_test::epsilons(T{8}));
    REQUIRE(std::abs(inside.point.y / big - T(0.5)) <= arnsf_test::epsilons(T{8}));
    REQUIRE(inside.point.z == o);
    REQUIRE(distance(wide, {o, big / T{2}, big}) == big);
    const TriangleClosestPoint<T> corner = closestPoint(wide, {big, big, big});
    checkWeights(corner.barycentric, arnsf_test::epsilons(T{8}));
    REQUIRE(arnsf::math::isFinite(corner.point));

    // A triangle of unit size and a point at the end of the range.
    const Triangle<T> unit = rightTriangle<T>();
    for (const Vector3<T>& p : {Vector3<T>{big, big, big}, Vector3<T>{-big, o, o}, Vector3<T>{o, o, -big}}) {
        const TriangleClosestPoint<T> result = closestPoint(unit, p);
        checkWeights(result.barycentric, arnsf_test::epsilons(T{8}));
        REQUIRE(arnsf::math::isFinite(result.point));
        REQUIRE(result.point.x >= o);
        REQUIRE(result.point.x <= T{4});
        REQUIRE(result.point.y >= o);
        REQUIRE(result.point.y <= T{4});
        REQUIRE(result.point.z == o);
    }

    // A subnormal triangle.
    const T s = std::numeric_limits<T>::denorm_min();
    const Triangle<T> tiny{{o, o, o}, {T{4} * s, o, o}, {o, T{4} * s, o}};
    checkResult(closestPoint(tiny, {s, s, s}), {s, s, o}, {h, T(0.25), T(0.25)});
    REQUIRE(distance(tiny, {s, s, s}) == s);
    // A point far away at the scale of this triangle.
    const TriangleClosestPoint<T> away = closestPoint(tiny, {T{1}, T{1}, T{1}});
    checkWeights(away.barycentric, arnsf_test::epsilons(T{8}));
    REQUIRE((away.point.x >= o && away.point.x <= T{4} * s));
    REQUIRE((away.point.y >= o && away.point.y <= T{4} * s));
    REQUIRE(away.point.z == o);
}

TEMPLATE_TEST_CASE("closestPoint(Triangle): rigid motion and flipped", "[geometry]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(0x4002);
    // Estimate for coordinates of this size; not a bound.
    const T tolerance = arnsf_test::epsilons(T{512});
    for (int i = 0; i < 100; ++i) {
        const Triangle<T> t{arnsf_test::randomVector<T>(rng, 4.0), arnsf_test::randomVector<T>(rng, 4.0),
                            arnsf_test::randomVector<T>(rng, 4.0)};
        const Vector3<T> p = arnsf_test::randomVector<T>(rng, 8.0);
        const std::optional<Vector3<T>> axis = arnsf::math::tryNormalize(arnsf_test::randomVector<T>(rng, 1.0));
        REQUIRE(axis);
        const arnsf::math::Transform<T> motion{
            arnsf::math::Quaternion<T>::fromAxisAngle(*axis, T(rng.uniform(-3.0, 3.0))),
            arnsf_test::randomVector<T>(rng, 4.0)};
        const T measured = distance(t, p);
        REQUIRE(std::abs(distance(transformed(motion, t), motion.apply(p)) - measured) <= tolerance);
        REQUIRE(std::abs(distance(flipped(t), p) - measured) <= tolerance);
    }
}

TEMPLATE_TEST_CASE("flipped(Triangle): the opposite orientation", "[geometry]", float, double) {
    using T = TestType;
    const Triangle<T> t = rightTriangle<T>();
    REQUIRE(flipped(t) == Triangle<T>{t.a, t.c, t.b});
    REQUIRE(flipped(flipped(t)) == t);
    REQUIRE(tryNormal(flipped(t)) == -*tryNormal(t));
}

TEMPLATE_TEST_CASE("tryBarycentric: hand-computed weights of the projection", "[geometry]", float, double) {
    using T = TestType;
    const Triangle<T> t = rightTriangle<T>();
    const T o{0};
    const auto check = [&t](const Vector3<T>& p, T u, T v, T w) {
        const std::optional<Barycentric<T>> weights = tryBarycentric(t, p);
        REQUIRE(weights);
        REQUIRE(weights->u == u);
        REQUIRE(weights->v == v);
        REQUIRE(weights->w == w);
    };
    check({T{1}, T{1}, T{7}}, T(0.5), T(0.25), T(0.25));
    check({T{4}, T{4}, o}, T{-1}, T{1}, T{1});
    check({T{-4}, o, T{-3}}, T{2}, T{-1}, o);
    check(t.b, o, T{1}, o);

    // The shape ratio of this triangle is 1/2.
    REQUIRE(tryBarycentric(t, {T{1}, T{1}, o}, T(0.25)));
    REQUIRE_FALSE(tryBarycentric(t, {T{1}, T{1}, o}, T(0.5)));
    REQUIRE_FALSE(tryBarycentric(Triangle<T>{t.a, t.b, t.b}, {T{1}, T{1}, o}));
    REQUIRE_FALSE(tryBarycentric(Triangle<T>{t.a, t.a, t.a}, t.a));
}

TEMPLATE_TEST_CASE("tryBarycentric: the ends of the finite range", "[geometry]", float, double) {
    using T = TestType;
    const T o{0};
    const T big = std::numeric_limits<T>::max();
    // b − a overflows: DEG halves the vertices, and the point with them.
    const Triangle<T> wide{{-big, o, o}, {big, o, o}, {o, big, o}};
    const std::optional<Barycentric<T>> weights = tryBarycentric(wide, {o, big / T{2}, o});
    REQUIRE(weights);
    REQUIRE(weights->u == T(0.25));
    REQUIRE(weights->v == T(0.25));
    REQUIRE(weights->w == T(0.5));

    // Far outside the conditional range: not representable, although not degenerate.
    const int small = sizeof(T) == sizeof(float) ? -60 : -500;
    const T s = std::scalbn(T{1}, small);
    const Triangle<T> tiny{{o, o, o}, {s, o, o}, {o, s, o}};
    REQUIRE_FALSE(isDegenerate(tiny));
    REQUIRE_FALSE(tryBarycentric(tiny, {big / T{4}, big / T{4}, o}));
}

namespace {

/// Every weight of `tryBarycentric` is within the bound `E_λ` of Lemma B of the exact one. For
/// triangles with shape ratio >= 2^-10 only, where the norms computed here in `double` agree with
/// the computed quantities that define the bound far better than the bound's own size.
template <class T>
void checkLemmaB(const Triangle<T>& t, const Vector3<T>& p) {
    const ExactVector a = exactVector(t.a);
    const ExactVector b = exactVector(t.b);
    const ExactVector c = exactVector(t.c);
    const ExactVector x = exactVector(p);
    const ExactVector cross = crossExact(difference(b, a), difference(c, a));
    const Rational crossSquared = dotExact(cross, cross);
    const Rational longestSquared = [&] {
        Rational longest{0};
        for (const ExactVector& edge : {difference(b, a), difference(c, b), difference(a, c)}) {
            const Rational squared = dotExact(edge, edge);
            longest = squared > longest ? squared : longest;
        }
        return longest;
    }();
    if (crossSquared.timesPow2(20) < longestSquared * longestSquared) {
        return;
    }
    const std::optional<Barycentric<T>> weights = tryBarycentric(t, p);
    REQUIRE(weights);

    const auto norm = [](const Vector3<T>& v) {
        const double vx = static_cast<double>(v.x);
        const double vy = static_cast<double>(v.y);
        const double vz = static_cast<double>(v.z);
        return std::hypot(vx, vy, vz);
    };
    const double epsilon = static_cast<double>(std::numeric_limits<T>::epsilon());
    const double u = epsilon / 2.0;
    const auto wide = [](const Vector3<T>& v) {
        return Vector3<double>{static_cast<double>(v.x), static_cast<double>(v.y), static_cast<double>(v.z)};
    };
    const Vector3<double> ad = wide(t.a);
    const Vector3<double> bd = wide(t.b);
    const Vector3<double> cd = wide(t.c);
    const double crossNorm = arnsf::math::length(arnsf::math::cross(bd - ad, cd - ad));
    const double longest = std::fmax(std::fmax(norm(t.b - t.a), norm(t.c - t.b)), norm(t.a - t.c));
    const double deltaN = 6.0 * epsilon * longest * longest / crossNorm + 2.0 * epsilon;
    const double kappa = deltaN / 2.0 + 1.4 * epsilon;

    struct Edge {
        ExactVector from, to;
        double length, offset;
        ExactVector start;
        T computed;
    };
    for (const Edge& edge : {Edge{a, b, norm(t.b - t.a), norm(p - t.a), a, weights->w},
                             Edge{b, c, norm(t.c - t.b), norm(p - t.b), b, weights->u},
                             Edge{c, a, norm(t.a - t.c), norm(p - t.c), c, weights->v}}) {
        const Rational exactWeight =
            dotExact(cross, crossExact(difference(edge.to, edge.from), difference(x, edge.start))) / crossSquared;
        const double errorF = (deltaN + 5.0 * epsilon) * edge.length * edge.offset * (1.0 + 8.0 * u);
        const double bound =
            (errorF / crossNorm + std::abs(static_cast<double>(edge.computed)) * (kappa + u)) / (1.0 - kappa);
        REQUIRE((exact(edge.computed) - exactWeight).abs() <= exact(bound));
    }
}

}  // namespace

TEMPLATE_TEST_CASE("tryBarycentric: within the bound of Lemma B", "[geometry]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(0x4003);
    for (int i = 0; i < 300; ++i) {
        const Triangle<T> t{arnsf_test::randomVector<T>(rng, 4.0), arnsf_test::randomVector<T>(rng, 4.0),
                            arnsf_test::randomVector<T>(rng, 4.0)};
        checkLemmaB(t, arnsf_test::randomVector<T>(rng, i % 2 == 0 ? 4.0 : 64.0));
    }
}

TEMPLATE_TEST_CASE("Bary-far: finite weights within E_lambda", "[geometry]", float, double) {
    using T = TestType;
    // ‖x − a‖ = 2^⌊emax/4⌋ · L, with L = √2 · 4 the longest edge.
    const int exponent = (std::numeric_limits<T>::max_exponent - 1) / 4;
    const T reach = std::scalbn(T{4}, exponent);
    const Triangle<T> t = rightTriangle<T>();
    for (const Vector3<T>& p : {Vector3<T>{reach, reach, T{0}}, Vector3<T>{-reach, reach, T{0}},
                                Vector3<T>{reach, T{0}, reach}, Vector3<T>{T{0}, -reach, -reach}}) {
        checkLemmaB(t, p);
        const std::optional<Barycentric<T>> weights = tryBarycentric(t, p);
        REQUIRE(weights);
        REQUIRE((std::isfinite(weights->u) && std::isfinite(weights->v) && std::isfinite(weights->w)));
    }
}

#if ARNSF_ASSERT_LEVEL < 2

// §8.5.6.0: without the expensive assertions non-finite input gives an unspecified result, never
// undefined behaviour (which only a UBSan build at such a level could detect here).
TEMPLATE_TEST_CASE("Triangle queries: non-finite input without assertions", "[geometry]", float, double) {
    using T = TestType;
    for (const T bad : {std::numeric_limits<T>::quiet_NaN(), std::numeric_limits<T>::infinity()}) {
        for (int slot = 0; slot < 12; ++slot) {
            Triangle<T> t{{}, {T{1}, T{0}, T{0}}, {T{0}, T{1}, T{0}}};
            Vector3<T> p{T{1}, T{1}, T{1}};
            Vector3<T>& v = slot < 3 ? t.a : slot < 6 ? t.b : slot < 9 ? t.c : p;
            (slot % 3 == 0 ? v.x : slot % 3 == 1 ? v.y : v.z) = bad;
            (void)closestPoint(t, p);
            (void)distance(t, p);
            CHECK_FALSE(tryBarycentric(t, p));
        }
    }
}

#endif
