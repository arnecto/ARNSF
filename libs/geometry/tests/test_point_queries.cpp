// SPDX-License-Identifier: Apache-2.0
//
// Point queries of Line, Ray, Segment, Sphere, Box and Capsule (TECHNICAL_SPECIFICATION
// §8.5.5.1–§8.5.5.3, §8.5.7). Accuracy and representable range of these queries are UNVERIFIED:
// nothing here is a guarantee of an operation.
//
// An assertion without a tolerance uses inputs for which every operation of the query is exact,
// states a result fixed by the specified operation sequence, or is an inequality or
// classification whose margin exceeds the estimated error. Each tolerance and margin rests on a
// first-order rounding estimate (u = eps/2), not a proven bound, for the well-scaled inputs of
// that test only.
//
// Estimates used below:
//  - rotate by a normalized quaternion is within 60u·‖v‖ of the exact rotation of v: the cross
//    products, the doubling and the two additions give <= 30u‖v‖, and a squared quaternion norm
//    within 10u of 1 adds <= 20u‖v‖;
//  - a sum, difference or dot product adds at most u times the magnitude of each term and
//    partial sum, a length at most 3u relative.

#include <arnsf/geometry/box.hpp>
#include <arnsf/geometry/capsule.hpp>
#include <arnsf/geometry/line.hpp>
#include <arnsf/geometry/ray.hpp>
#include <arnsf/geometry/segment.hpp>
#include <arnsf/geometry/sphere.hpp>

#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <limits>
#include <numbers>

using namespace arnsf::geometry;
using arnsf::math::approxEqual;
using arnsf::math::length;
using arnsf::math::Quaternion;
using arnsf::math::Transform;
using arnsf::math::Vector3;
using arnsf_test::epsilons;

// The queries have preconditions, so they are not noexcept.
static_assert(!noexcept(closestPoint(Lined{}, Vector3<double>{})));
static_assert(!noexcept(closestPoint(Rayd{}, Vector3<double>{})));
static_assert(!noexcept(closestPoint(Segmentd{}, Vector3<double>{})));
static_assert(!noexcept(closestPoint(Sphered{}, Vector3<double>{})));
static_assert(!noexcept(closestPoint(Boxd{}, Vector3<double>{})));
static_assert(!noexcept(closestPoint(Capsuled{}, Vector3<double>{})));
static_assert(!noexcept(distance(Lined{}, Vector3<double>{})));
static_assert(!noexcept(distance(Rayd{}, Vector3<double>{})));
static_assert(!noexcept(distance(Segmentd{}, Vector3<double>{})));
static_assert(!noexcept(distance(Sphered{}, Vector3<double>{})));
static_assert(!noexcept(distance(Boxd{}, Vector3<double>{})));
static_assert(!noexcept(distance(Capsuled{}, Vector3<double>{})));
static_assert(!noexcept(signedDistance(Sphered{}, Vector3<double>{})));
static_assert(!noexcept(signedDistance(Boxd{}, Vector3<double>{})));
static_assert(!noexcept(signedDistance(Capsuled{}, Vector3<double>{})));
static_assert(!noexcept(contains(Sphered{}, Vector3<double>{})));
static_assert(!noexcept(contains(Boxd{}, Vector3<double>{}, 0.0)));
static_assert(!noexcept(contains(Capsuled{}, Vector3<double>{}, 0.0)));

namespace {

template <class T>
Vector3<T> vec(double x, double y, double z) {
    return {static_cast<T>(x), static_cast<T>(y), static_cast<T>(z)};
}

template <class T>
bool close(const Vector3<T>& a, const Vector3<T>& b, T tolerance) {
    return approxEqual(a, b, tolerance, T{0});
}

template <class T>
Sphere<T> makeSphere(const Vector3<T>& center, T radius) {
    const auto sphere = Sphere<T>::tryFromCenterRadius(center, radius);
    REQUIRE(sphere);
    return *sphere;
}

template <class T>
Box<T> makeBox(const Transform<T>& pose, const Vector3<T>& halfExtents) {
    const auto box = Box<T>::tryFromPoseHalfExtents(pose, halfExtents);
    REQUIRE(box);
    return *box;
}

template <class T>
Capsule<T> makeCapsule(const Vector3<T>& start, const Vector3<T>& end, T radius) {
    const auto capsule = Capsule<T>::tryFromSegmentRadius(Segment<T>{start, end}, radius);
    REQUIRE(capsule);
    return *capsule;
}

/// The point lies outside the solid and its closest point, distance and signed distance are the
/// given ones, all exactly.
template <class T, class Solid>
void requireOutside(const Solid& solid, const Vector3<T>& p, const Vector3<T>& closest, T expected) {
    REQUIRE_FALSE(contains(solid, p));
    REQUIRE(closestPoint(solid, p) == closest);
    REQUIRE(signedDistance(solid, p) == expected);
    REQUIRE(distance(solid, p) == expected);
    REQUIRE(contains(solid, p, expected));
    REQUIRE_FALSE(contains(solid, p, expected / T{2}));
}

/// The point belongs to the solid; `depth` is minus its signed distance, exactly.
template <class T, class Solid>
void requireInside(const Solid& solid, const Vector3<T>& p, T depth) {
    REQUIRE(contains(solid, p));
    REQUIRE(closestPoint(solid, p) == p);
    REQUIRE(signedDistance(solid, p) == -depth);
    REQUIRE(distance(solid, p) == T{0});
    REQUIRE(contains(solid, p, T{0}));
    REQUIRE(contains(solid, p, -depth));
    REQUIRE_FALSE(contains(solid, p, -depth - T{1}));
}

}  // namespace

TEMPLATE_TEST_CASE("point queries: line and ray, hand-computed", "[geometry][queries]", float, double) {
    using T = TestType;
    const Vector3<T> origin = vec<T>(1, 1, 1);
    const auto line = Line<T>::tryNormalizing(origin, vec<T>(2, 0, 0));
    const auto ray = Ray<T>::tryNormalizing(origin, vec<T>(2, 0, 0));
    REQUIRE((line && ray));

    const Vector3<T> ahead = vec<T>(4, 5, 1);
    for (const PointOnLine<T> result : {closestPoint(*line, ahead), closestPoint(*ray, ahead)}) {
        REQUIRE(result.point == vec<T>(4, 1, 1));
        REQUIRE(result.t == T{3});
    }
    REQUIRE(distance(*line, ahead) == T{4});
    REQUIRE(distance(*ray, ahead) == T{4});

    // Behind the origin the ray clamps to it and the line does not.
    const Vector3<T> behind = vec<T>(-2, 5, 1);
    REQUIRE(closestPoint(*line, behind).point == vec<T>(-2, 1, 1));
    REQUIRE(closestPoint(*line, behind).t == T{-3});
    REQUIRE(distance(*line, behind) == T{4});
    REQUIRE(closestPoint(*ray, behind).point == origin);
    REQUIRE(closestPoint(*ray, behind).t == T{0});
    REQUIRE_FALSE(std::signbit(closestPoint(*ray, behind).t));
    REQUIRE(distance(*ray, behind) == T{5});

    // The origin belongs to the ray.
    REQUIRE(closestPoint(*ray, origin).t == T{0});
    REQUIRE(distance(*ray, origin) == T{0});
}

TEMPLATE_TEST_CASE("point queries: segment, hand-computed", "[geometry][queries]", float, double) {
    using T = TestType;
    const Segment<T> segment{vec<T>(0, 0, 0), vec<T>(10, 0, 0)};

    REQUIRE(closestPoint(segment, vec<T>(5, 2, 0)).point == vec<T>(5, 0, 0));
    REQUIRE(closestPoint(segment, vec<T>(5, 2, 0)).t == T(0.5));
    REQUIRE(distance(segment, vec<T>(5, 2, 0)) == T{2});

    REQUIRE(closestPoint(segment, vec<T>(-3, 4, 0)).point == segment.start);
    REQUIRE(closestPoint(segment, vec<T>(-3, 4, 0)).t == T{0});
    REQUIRE(distance(segment, vec<T>(-3, 4, 0)) == T{5});

    REQUIRE(closestPoint(segment, vec<T>(13, 4, 0)).point == segment.end);
    REQUIRE(closestPoint(segment, vec<T>(13, 4, 0)).t == T{1});
    REQUIRE(distance(segment, vec<T>(13, 4, 0)) == T{5});

    // Both endpoints belong to the segment and are returned exactly, also when start + axis does
    // not round to end: here end - start rounds to -1.
    const Segment<T> general{vec<T>(1, 0, 0), Vector3<T>{std::numeric_limits<T>::epsilon() / T{8}, T{0}, T{0}}};
    REQUIRE(general.start + (general.end - general.start) != general.end);
    REQUIRE(closestPoint(general, general.start).point == general.start);
    REQUIRE(closestPoint(general, general.start).t == T{0});
    REQUIRE(closestPoint(general, general.end).point == general.end);
    REQUIRE(closestPoint(general, general.end).t == T{1});
    REQUIRE(distance(general, general.end) == T{0});
    REQUIRE(closestPoint(general, vec<T>(-3, 0, 0)).point == general.end);
}

TEMPLATE_TEST_CASE("point queries: sphere, hand-computed", "[geometry][queries]", float, double) {
    using T = TestType;
    const Vector3<T> center = vec<T>(1, 2, 3);
    const Sphere<T> sphere = makeSphere(center, T{5});

    requireOutside(sphere, vec<T>(7, 10, 3), vec<T>(4, 6, 3), T{5});
    requireInside(sphere, center, T{5});

    const Vector3<T> surface = vec<T>(4, 6, 3);
    requireInside(sphere, surface, T{0});
}

TEMPLATE_TEST_CASE("point queries: capsule, hand-computed", "[geometry][queries]", float, double) {
    using T = TestType;
    const Capsule<T> capsule = makeCapsule(vec<T>(0, 0, 0), vec<T>(10, 0, 0), T{2});

    requireOutside(capsule, vec<T>(5, 0, 4), vec<T>(5, 0, 2), T{2});
    requireOutside(capsule, vec<T>(14, 0, 0), vec<T>(12, 0, 0), T{2});
    requireOutside(capsule, vec<T>(-4, 0, 0), vec<T>(-2, 0, 0), T{2});
    requireInside(capsule, vec<T>(5, 0, 0), T{2});
    requireInside(capsule, vec<T>(5, 2, 0), T{0});
    requireInside(capsule, vec<T>(12, 0, 0), T{0});
}

TEMPLATE_TEST_CASE("point queries: axis-aligned box, hand-computed", "[geometry][queries]", float, double) {
    using T = TestType;
    // Identity rotation: the change of frame is one exact subtraction and addition.
    const Box<T> box = makeBox<T>({Quaternion<T>::identity(), vec<T>(10, 0, 0)}, vec<T>(1, 2, 3));

    requireOutside(box, vec<T>(14, 6, 3), vec<T>(11, 2, 3), T{5});
    requireOutside(box, vec<T>(5, 0, 0), vec<T>(9, 0, 0), T{4});
    requireInside(box, vec<T>(10, 0, 0), T{1});
    requireInside(box, vec<T>(10.5, 0, 0), T(0.5));
    requireInside(box, vec<T>(11, 0, 0), T{0});   // face
    requireInside(box, vec<T>(11, 2, 0), T{0});   // edge
    requireInside(box, vec<T>(9, -2, -3), T{0});  // vertex
}

TEMPLATE_TEST_CASE("point queries: rotated box", "[geometry][queries]", float, double) {
    using T = TestType;
    // 90° about +Z: the box axis x lies along world Y and the box axis y along world -X.
    const Box<T> box =
        makeBox<T>({Quaternion<T>::fromAxisAngle(Vector3<T>::unitZ(), std::numbers::pi_v<T> / T{2}), vec<T>(10, 0, 0)},
                   vec<T>(1, 2, 3));
    // Local coordinates: rotate (60u) and a quaternion built from pi/2, sin and cos (< 10u), on
    // vectors of length <= 4: < 280u. Mapping the clamped point back and translating adds
    // < 90u. Tolerance: 32 eps * 10 = 640u.
    const T tol = epsilons(T{32}) * T{10};

    REQUIRE_FALSE(contains(box, vec<T>(10, 4, 0)));
    REQUIRE(close(closestPoint(box, vec<T>(10, 4, 0)), vec<T>(10, 1, 0), tol));
    REQUIRE(std::abs(signedDistance(box, vec<T>(10, 4, 0)) - T{3}) <= tol);
    // Inside only because the box is rotated (world x reaches the half-extent 2).
    REQUIRE(contains(box, vec<T>(11.5, 0, 0)));
    REQUIRE(closestPoint(box, vec<T>(11.5, 0, 0)) == vec<T>(11.5, 0, 0));
    REQUIRE_FALSE(contains(box, vec<T>(12.5, 0, 0)));
    REQUIRE(std::abs(signedDistance(box, vec<T>(12.5, 0, 0)) - T(0.5)) <= tol);
    REQUIRE(std::abs(signedDistance(box, vec<T>(10, 0.5, 0)) + T(0.5)) <= tol);
}

TEMPLATE_TEST_CASE("point queries: a box rotation inside the isUnit tolerance is normalized", "[geometry][queries]",
                   float, double) {
    using T = TestType;
    const Quaternion<T> q = Quaternion<T>::fromAxisAngle(Vector3<T>::unitZ(), std::numbers::pi_v<T> / T{2});
    const T scale = T{1} + arnsf::math::sqrtEpsilon<T>() / T{4};
    const Quaternion<T> scaled = Quaternion<T>::fromXYZW(q.x * scale, q.y * scale, q.z * scale, q.w * scale);
    REQUIRE(arnsf::math::isUnit(scaled));

    const Box<T> unitBox = makeBox<T>({q, Vector3<T>::zero()}, vec<T>(1, 1, 1));
    const Box<T> scaledBox = makeBox<T>({scaled, Vector3<T>::zero()}, vec<T>(1, 1, 1));
    const Vector3<T> p = vec<T>(100, 30, 0);
    // Both q-hats differ by <= 18u (9u per component), so their rotations differ by <= 36u rad:
    // < 3800u on a vector of length < 105. Each side rounds by < 7000u more: < 18000u together.
    // Tolerance: 128 eps * 100 = 25600u. Without normalization the signed distance and the
    // distance would differ by the order of sqrt(eps) * 100. The closest point, clamped and mapped
    // back near the box, would differ only by the order of sqrt(eps), which exceeds the tolerance
    // for double but not for float.
    const T tol = epsilons(T{128}) * T{100};
    REQUIRE(close(closestPoint(scaledBox, p), closestPoint(unitBox, p), tol));
    REQUIRE(std::abs(signedDistance(scaledBox, p) - signedDistance(unitBox, p)) <= tol);
    REQUIRE(std::abs(distance(scaledBox, p) - distance(unitBox, p)) <= tol);
}

TEMPLATE_TEST_CASE("point queries: zero-length and near-degenerate segments", "[geometry][queries]", float, double) {
    using T = TestType;
    const Vector3<T> a = vec<T>(1, 2, 3);
    const Segment<T> point{a, a};
    REQUIRE(closestPoint(point, vec<T>(4, 6, 3)).point == a);
    REQUIRE(closestPoint(point, vec<T>(4, 6, 3)).t == T{0});
    REQUIRE(distance(point, vec<T>(4, 6, 3)) == T{5});
    // p - start overflows; the zero-length segment is still its start.
    const T huge = std::numeric_limits<T>::max();
    const Segment<T> farPoint{Vector3<T>{huge, T{0}, T{0}}, Vector3<T>{huge, T{0}, T{0}}};
    REQUIRE(closestPoint(farPoint, Vector3<T>{-huge, T{0}, T{0}}).point == farPoint.start);

    // Length one eps: the projection is clamped to an endpoint.
    const Segment<T> tiny{vec<T>(1, 0, 0), Vector3<T>{T{1} + std::numeric_limits<T>::epsilon(), T{0}, T{0}}};
    REQUIRE(closestPoint(tiny, vec<T>(5, 3, 0)).point == tiny.end);
    REQUIRE(closestPoint(tiny, vec<T>(5, 3, 0)).t == T{1});
    REQUIRE(closestPoint(tiny, vec<T>(0, 3, 0)).point == tiny.start);
    REQUIRE(closestPoint(tiny, vec<T>(0, 3, 0)).t == T{0});

    // The squared length underflows to zero: still no division by it.
    const Segment<T> underflow{Vector3<T>::zero(), Vector3<T>{std::numeric_limits<T>::min(), T{0}, T{0}}};
    REQUIRE(closestPoint(underflow, vec<T>(5, 3, 0)).point == underflow.end);
    REQUIRE(closestPoint(underflow, vec<T>(5, 3, 0)).t == T{1});
    REQUIRE(closestPoint(underflow, vec<T>(-5, 3, 0)).point == underflow.start);
    REQUIRE(closestPoint(underflow, vec<T>(-5, 3, 0)).t == T{0});

    // A short segment still gives an interior parameter; powers of two keep it exact.
    const T h = T(0x1p-40);
    const Segment<T> shortSegment{Vector3<T>::zero(), Vector3<T>{h, T{0}, T{0}}};
    const PointOnLine<T> middle = closestPoint(shortSegment, Vector3<T>{h / T{2}, T{1}, T{0}});
    REQUIRE(middle.t == T(0.5));
    REQUIRE(middle.point == Vector3<T>{h / T{2}, T{0}, T{0}});
}

TEMPLATE_TEST_CASE("point queries: zero radius", "[geometry][queries]", float, double) {
    using T = TestType;
    const Vector3<T> c = vec<T>(1, 2, 3);
    const Sphere<T> point = makeSphere(c, T{0});
    requireOutside(point, vec<T>(4, 6, 3), c, T{5});
    requireInside(point, c, T{0});

    // A capsule of radius 0 is its segment.
    const Capsule<T> segment = makeCapsule(vec<T>(0, 0, 0), vec<T>(10, 0, 0), T{0});
    requireOutside(segment, vec<T>(5, 0.5, 0), vec<T>(5, 0, 0), T(0.5));
    requireInside(segment, vec<T>(5, 0, 0), T{0});
    requireInside(segment, vec<T>(10, 0, 0), T{0});

    // A zero-length capsule is a sphere (the closest point of its segment is its start), and with
    // radius 0 a point.
    const Sphere<T> sphere = makeSphere(c, T{5});
    const Capsule<T> ball = makeCapsule(c, c, T{5});
    for (const Vector3<T>& p : {c, vec<T>(4, 6, 3), vec<T>(7, 10, 3), vec<T>(0.3, -7, 11)}) {
        REQUIRE(contains(ball, p) == contains(sphere, p));
        REQUIRE(closestPoint(ball, p) == closestPoint(sphere, p));
        REQUIRE(signedDistance(ball, p) == signedDistance(sphere, p));
        REQUIRE(distance(ball, p) == distance(sphere, p));
    }
    requireOutside(makeCapsule(c, c, T{0}), vec<T>(4, 6, 3), c, T{5});
    requireInside(makeCapsule(c, c, T{0}), c, T{0});

    // Near zero length the capsule stays close to the ball; these inputs are exact.
    const T h = T(0x1p-40);
    const Capsule<T> nearly = makeCapsule(Vector3<T>::zero(), Vector3<T>{h, T{0}, T{0}}, T{2});
    requireOutside(nearly, vec<T>(-4, 0, 0), vec<T>(-2, 0, 0), T{2});
    requireOutside(nearly, Vector3<T>{h / T{2}, T{4}, T{0}}, Vector3<T>{h / T{2}, T{2}, T{0}}, T{2});
}

TEMPLATE_TEST_CASE("point queries: zero half-extents", "[geometry][queries]", float, double) {
    using T = TestType;
    const Transform<T> identity{};

    const Box<T> rectangle = makeBox(identity, vec<T>(1, 2, 0));
    requireOutside(rectangle, vec<T>(4, 6, 0), vec<T>(1, 2, 0), T{5});
    requireOutside(rectangle, vec<T>(0, 0, 4), vec<T>(0, 0, 0), T{4});
    requireInside(rectangle, vec<T>(0.5, 0.5, 0), T{0});

    const Box<T> segment = makeBox(identity, vec<T>(1, 0, 0));
    requireOutside(segment, vec<T>(4, 4, 0), vec<T>(1, 0, 0), T{5});
    requireInside(segment, vec<T>(0.5, 0, 0), T{0});

    const Box<T> point = makeBox(identity, vec<T>(0, 0, 0));
    requireOutside(point, vec<T>(3, 4, 0), vec<T>(0, 0, 0), T{5});
    requireInside(point, vec<T>(0, 0, 0), T{0});

    // A thin box; these inputs are exact.
    const Box<T> thin = makeBox(identity, vec<T>(1, 2, 0x1p-10));
    requireOutside(thin, vec<T>(0, 0, 4), vec<T>(0, 0, 0x1p-10), static_cast<T>(4.0 - 0x1p-10));
    requireInside(thin, vec<T>(0, 0, 0x1p-10), T{0});
    REQUIRE_FALSE(contains(thin, vec<T>(0, 0, 0x1p-9)));
}

// Property tests. Every input component is below 10 in magnitude (norms < 17.4, differences
// < 35), radii and half-extents are at most 5. For these magnitudes a computed closest point,
// distance or signed distance is estimated to be within 3000u of its exact value: the largest
// case is the box, with a change of frame (rotate, 60u * 35), the map back and the translation.
// The tolerance 128 eps * 35 = 8960u covers the difference of two computed values and the
// rounding of a sampled point.
namespace {

template <class T>
T propertyTolerance() {
    return epsilons(T{128}) * T{35};
}

template <class T>
Vector3<T> randomHalfExtents(arnsf_test::DeterministicRng& rng, double low) {
    return {static_cast<T>(rng.uniform(low, 5.0)), static_cast<T>(rng.uniform(low, 5.0)),
            static_cast<T>(rng.uniform(low, 5.0))};
}

/// A point of the box: local coordinates uniform within `fraction` of the half-extents.
template <class T>
Vector3<T> samplePointOfBox(arnsf_test::DeterministicRng& rng, const Box<T>& box, double fraction) {
    const Vector3<T> h = box.halfExtents();
    const Vector3<T> local{static_cast<T>(fraction * rng.uniform(-1.0, 1.0)) * h.x,
                           static_cast<T>(fraction * rng.uniform(-1.0, 1.0)) * h.y,
                           static_cast<T>(fraction * rng.uniform(-1.0, 1.0)) * h.z};
    return box.pose().apply(local);
}

}  // namespace

TEMPLATE_TEST_CASE("point queries: no sampled point is closer (property)", "[geometry][queries]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(8502U);
    const T tol = propertyTolerance<T>();
    for (int i = 0; i < 300; ++i) {
        const Vector3<T> a = arnsf_test::randomVector<T>(rng, 10.0);
        const Vector3<T> b = arnsf_test::randomVector<T>(rng, 10.0);
        const Vector3<T> d = arnsf_test::randomUnitVector<T>(rng);
        const Vector3<T> p = arnsf_test::randomVector<T>(rng, 10.0);
        const T radius = static_cast<T>(rng.uniform(0.0, 5.0));

        const auto line = Line<T>::tryNormalizing(a, d);
        const auto ray = Ray<T>::tryNormalizing(a, d);
        REQUIRE((line && ray));
        const Segment<T> segment{a, b};
        const Sphere<T> sphere = makeSphere(a, radius);
        const Box<T> box = makeBox<T>({arnsf_test::randomUnitQuaternion<T>(rng), a}, randomHalfExtents<T>(rng, 0.0));
        const Capsule<T> capsule = makeCapsule(a, b, radius);

        const PointOnLine<T> onLine = closestPoint(*line, p);
        const PointOnLine<T> onRay = closestPoint(*ray, p);
        const PointOnLine<T> onSegment = closestPoint(segment, p);
        // Fixed by the operation sequence.
        REQUIRE(onRay.t >= T{0});
        REQUIRE((onSegment.t >= T{0} && onSegment.t <= T{1}));
        REQUIRE(distance(*line, p) == length(p - onLine.point));
        REQUIRE(distance(*ray, p) == length(p - onRay.point));
        REQUIRE(distance(segment, p) == length(p - onSegment.point));
        // The closest points of the solids belong to them.
        REQUIRE(signedDistance(sphere, closestPoint(sphere, p)) <= tol);
        REQUIRE(signedDistance(box, closestPoint(box, p)) <= tol);
        REQUIRE(signedDistance(capsule, closestPoint(capsule, p)) <= tol);

        for (int k = 0; k < 16; ++k) {
            const T s = static_cast<T>(rng.uniform(-40.0, 40.0));
            REQUIRE(distance(*line, p) <= length(p - (line->origin() + line->direction() * s)) + tol);
            REQUIRE(distance(*ray, p) <= length(p - (ray->origin() + ray->direction() * std::abs(s))) + tol);
            const T f = static_cast<T>(rng.uniform01());
            const Vector3<T> onAxis = a + (b - a) * f;
            REQUIRE(distance(segment, p) <= length(p - onAxis) + tol);

            const Vector3<T> offset = arnsf_test::randomUnitVector<T>(rng) * (radius * static_cast<T>(rng.uniform01()));
            REQUIRE(distance(sphere, p) <= length(p - (a + offset)) + tol);
            REQUIRE(distance(capsule, p) <= length(p - (onAxis + offset)) + tol);
            REQUIRE(distance(box, p) <= length(p - samplePointOfBox(rng, box, 1.0)) + tol);
        }
    }
}

namespace {

template <class T, class Solid>
int requireConsistentQueries(const Solid& solid, const Vector3<T>& p) {
    const T tol = propertyTolerance<T>();
    const T signedValue = signedDistance(solid, p);
    const T value = distance(solid, p);
    const Vector3<T> closest = closestPoint(solid, p);
    // Fixed by the operation sequence.
    REQUIRE(value == (signedValue > T{0} ? signedValue : T{0}));
    REQUIRE(contains(solid, p, signedValue));
    if (contains(solid, p)) {
        REQUIRE(closest == p);
    }
    REQUIRE(std::abs(length(p - closest) - value) <= tol);
    // Away from the surface the zero-tolerance test agrees with the sign.
    if (signedValue > tol) {
        REQUIRE_FALSE(contains(solid, p));
        REQUIRE(std::abs(signedDistance(solid, closest)) <= tol);
        REQUIRE(contains(solid, closest, tol));
        return 1;
    }
    if (signedValue < -tol) {
        REQUIRE(contains(solid, p));
    }
    return 0;
}

template <class T, class Solid>
void requireInterior(const Solid& solid, const Vector3<T>& q) {
    REQUIRE(contains(solid, q));
    REQUIRE(closestPoint(solid, q) == q);
    REQUIRE(distance(solid, q) == T{0});
    REQUIRE(signedDistance(solid, q) < T{0});
}

}  // namespace

TEMPLATE_TEST_CASE("point queries: distance, signed distance, closest point and containment agree (property)",
                   "[geometry][queries]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(8503U);
    int outside = 0;
    for (int i = 0; i < 1000; ++i) {
        const Vector3<T> a = arnsf_test::randomVector<T>(rng, 10.0);
        const Vector3<T> b = arnsf_test::randomVector<T>(rng, 10.0);
        const Vector3<T> p = arnsf_test::randomVector<T>(rng, 10.0);
        const T radius = static_cast<T>(rng.uniform(1.0, 5.0));
        const Sphere<T> sphere = makeSphere(a, radius);
        const Box<T> box = makeBox<T>({arnsf_test::randomUnitQuaternion<T>(rng), a}, randomHalfExtents<T>(rng, 1.0));
        const Capsule<T> capsule = makeCapsule(a, b, radius);

        outside += requireConsistentQueries(sphere, p);
        outside += requireConsistentQueries(box, p);
        outside += requireConsistentQueries(capsule, p);

        // Points at least 0.5 inside each solid.
        const Vector3<T> offset = arnsf_test::randomUnitVector<T>(rng) * (radius / T{2});
        requireInterior(sphere, a + offset);
        requireInterior(capsule, a + (b - a) * static_cast<T>(rng.uniform01()) + offset);
        requireInterior(box, samplePointOfBox(rng, box, 0.5));
    }
    // Both sides of the surfaces were exercised (the interior points are the other side).
    REQUIRE(outside > 1000);
}

// Rigid-motion invariance. Segments and capsule axes have length 5 to 10, which bounds the
// conditioning of the segment projection by |p - start| / length <= 7 (|p - start| < 35).
// Estimated errors: a transformed point of norm < 28 is within 1700u of the exact one (rotate and
// translation), a transformed axis within 2800u. The largest effect is on the closest point of a
// segment: the endpoint errors (< 1700u), the error of p (< 1100u) and the axis error times the
// conditioning (< 19600u) give < 22400u. The projection onto the capsule's ball adds < 1100u, and
// the roundings of both queries and of mapping the first result < 3000u. Tolerance:
// 512 eps * 35 = 35840u.
TEMPLATE_TEST_CASE("point queries: rigid-motion invariance (property)", "[geometry][queries]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(8504U);
    const T tol = epsilons(T{512}) * T{35};
    for (int i = 0; i < 1000; ++i) {
        const Transform<T> t{arnsf_test::randomUnitQuaternion<T>(rng), arnsf_test::randomVector<T>(rng, 10.0)};
        const Vector3<T> a = arnsf_test::randomVector<T>(rng, 10.0);
        const Vector3<T> d = arnsf_test::randomUnitVector<T>(rng);
        const Vector3<T> b = a + arnsf_test::randomUnitVector<T>(rng) * static_cast<T>(rng.uniform(5.0, 10.0));
        const Vector3<T> p = arnsf_test::randomVector<T>(rng, 10.0);
        const Vector3<T> movedP = t.apply(p);
        const T radius = static_cast<T>(rng.uniform(0.0, 5.0));

        const auto checkOnLine = [&](const auto& primitive) {
            const auto moved = transformed(t, primitive);
            const PointOnLine<T> before = closestPoint(primitive, p);
            const PointOnLine<T> after = closestPoint(moved, movedP);
            REQUIRE(close(after.point, t.apply(before.point), tol));
            REQUIRE(std::abs(after.t - before.t) <= tol);
            REQUIRE(std::abs(distance(moved, movedP) - distance(primitive, p)) <= tol);
        };
        const auto line = Line<T>::tryNormalizing(a, d);
        const auto ray = Ray<T>::tryNormalizing(a, d);
        REQUIRE((line && ray));
        checkOnLine(*line);
        checkOnLine(*ray);
        checkOnLine(Segment<T>{a, b});

        const auto checkSolid = [&](const auto& solid) {
            const auto moved = transformed(t, solid);
            REQUIRE(close(closestPoint(moved, movedP), t.apply(closestPoint(solid, p)), tol));
            REQUIRE(std::abs(signedDistance(moved, movedP) - signedDistance(solid, p)) <= tol);
            REQUIRE(std::abs(distance(moved, movedP) - distance(solid, p)) <= tol);
            if (signedDistance(solid, p) < -tol) {
                REQUIRE(contains(moved, movedP));
            }
            if (signedDistance(solid, p) > tol) {
                REQUIRE_FALSE(contains(moved, movedP));
            }
        };
        checkSolid(makeSphere(a, radius));
        checkSolid(makeBox<T>({arnsf_test::randomUnitQuaternion<T>(rng), a}, randomHalfExtents<T>(rng, 0.0)));
        checkSolid(makeCapsule(a, b, radius));
    }
}
