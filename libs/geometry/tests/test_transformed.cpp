// SPDX-License-Identifier: Apache-2.0
//
// Rigid transformation of the primitives (TECHNICAL_SPECIFICATION §8.5.5.6). The numerical
// accuracy of `transformed` is UNVERIFIED. Each tolerance below is justified by a first-order
// rounding estimate (u = eps/2) for the well-scaled inputs of that test only, with sin and cos
// assumed within one ulp; none is a guarantee of the operation.

#include <arnsf/geometry/box.hpp>
#include <arnsf/geometry/capsule.hpp>
#include <arnsf/geometry/line.hpp>
#include <arnsf/geometry/ray.hpp>
#include <arnsf/geometry/segment.hpp>
#include <arnsf/geometry/sphere.hpp>
#include <arnsf/geometry/triangle.hpp>

#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <limits>
#include <numbers>

using namespace arnsf::geometry;
using arnsf::math::approxEqual;
using arnsf::math::Quaternion;
using arnsf::math::sameRotation;
using arnsf::math::Transform;
using arnsf::math::Vector3;
using arnsf_test::epsilons;

// transformed has preconditions, so it is not noexcept.
static_assert(!noexcept(transformed(Transform<double>{}, Lined{})));
static_assert(!noexcept(transformed(Transform<double>{}, Rayd{})));
static_assert(!noexcept(transformed(Transform<double>{}, Segmentd{})));
static_assert(!noexcept(transformed(Transform<double>{}, Triangled{})));
static_assert(!noexcept(transformed(Transform<double>{}, Sphered{})));
static_assert(!noexcept(transformed(Transform<double>{}, Boxd{})));
static_assert(!noexcept(transformed(Transform<double>{}, Capsuled{})));

static_assert(detail::kMaxInputMagnitude<double> == 0x1p970);
static_assert(detail::kMaxInputMagnitude<float> == 0x1p103F);

namespace {

/// 90° about +Z (maps +X to +Y), then a translation by (10, 0, 0).
template <class T>
Transform<T> quarterTurn() {
    return {Quaternion<T>::fromAxisAngle(Vector3<T>::unitZ(), std::numbers::pi_v<T> / T{2}),
            Vector3<T>{T{10}, T{0}, T{0}}};
}

/// Absolute tolerance for the hand-computed quarter turn. Rotated vectors have norm <= 4 and
/// results magnitude <= 11. Quaternion components (sin, cos, normalize) carry <= 6u relative
/// error each, which moves a rotated point by <= 50u; the roundings in rotate and in adding the
/// translation add <= 40u. The tolerance 8 eps * 10 = 160u covers the sum.
template <class T>
T handTolerance() {
    return epsilons(T{8}) * T{10};
}

template <class T>
bool close(const Vector3<T>& a, const Vector3<T>& b, T tolerance) {
    return approxEqual(a, b, tolerance, T{0});
}

}  // namespace

TEMPLATE_TEST_CASE("transformed: hand-computed quarter turn", "[geometry][transformed]", float, double) {
    using T = TestType;
    const Transform<T> t = quarterTurn<T>();
    const T tol = handTolerance<T>();
    // (1, 0, 0) -> (10, 1, 0) and (0, 2, 3) -> (8, 0, 3).
    const Vector3<T> p{T{1}, T{0}, T{0}};
    const Vector3<T> q{T{0}, T{2}, T{3}};
    const Vector3<T> tp{T{10}, T{1}, T{0}};
    const Vector3<T> tq{T{8}, T{0}, T{3}};

    const auto line = Line<T>::tryNormalizing(p, Vector3<T>::unitX());
    REQUIRE(line);
    const Line<T> movedLine = transformed(t, *line);
    REQUIRE(close(movedLine.origin(), tp, tol));
    REQUIRE(close(movedLine.direction(), Vector3<T>::unitY(), tol));

    const auto ray = Ray<T>::tryNormalizing(q, Vector3<T>::unitY());
    REQUIRE(ray);
    const Ray<T> movedRay = transformed(t, *ray);
    REQUIRE(close(movedRay.origin(), tq, tol));
    REQUIRE(close(movedRay.direction(), -Vector3<T>::unitX(), tol));

    const Segment<T> segment = transformed(t, Segment<T>{p, q});
    REQUIRE(close(segment.start, tp, tol));
    REQUIRE(close(segment.end, tq, tol));

    const Triangle<T> triangle = transformed(t, Triangle<T>{p, q, Vector3<T>::zero()});
    REQUIRE(close(triangle.a, tp, tol));
    REQUIRE(close(triangle.b, tq, tol));
    REQUIRE(close(triangle.c, t.translation, tol));

    const auto sphere = Sphere<T>::tryFromCenterRadius(q, T{2});
    REQUIRE(sphere);
    const Sphere<T> movedSphere = transformed(t, *sphere);
    REQUIRE(close(movedSphere.center(), tq, tol));
    REQUIRE(movedSphere.radius() == T{2});

    const Transform<T> pose{Quaternion<T>::fromAxisAngle(Vector3<T>::unitX(), std::numbers::pi_v<T> / T{2}), p};
    const Vector3<T> h{T{1}, T{2}, T{3}};
    const auto box = Box<T>::tryFromPoseHalfExtents(pose, h);
    REQUIRE(box);
    const Box<T> movedBox = transformed(t, *box);
    REQUIRE(close(movedBox.pose().translation, tp, tol));
    REQUIRE(movedBox.halfExtents() == h);
    // Composition order: the frame transform is applied after the box pose.
    // Both products are rounded independently and one is normalized: each component differs by
    // <= 20u, hence by <= 40u in the 4-component norm, so the angle between them is <= 80u;
    // angularDistance itself adds < 20u. Tolerance: 64 eps = 128u.
    REQUIRE(sameRotation(movedBox.pose().rotation, t.rotation * pose.rotation, epsilons(T{64})));
    // Box axes: x -> X -> Y, y -> Z -> Z, z -> -Y -> X.
    REQUIRE(close(movedBox.pose().rotate(Vector3<T>::unitX()), Vector3<T>::unitY(), tol));
    REQUIRE(close(movedBox.pose().rotate(Vector3<T>::unitY()), Vector3<T>::unitZ(), tol));
    REQUIRE(close(movedBox.pose().rotate(Vector3<T>::unitZ()), Vector3<T>::unitX(), tol));

    const auto capsule = Capsule<T>::tryFromSegmentRadius(Segment<T>{p, q}, T{2});
    REQUIRE(capsule);
    const Capsule<T> movedCapsule = transformed(t, *capsule);
    REQUIRE(close(movedCapsule.segment().start, tp, tol));
    REQUIRE(close(movedCapsule.segment().end, tq, tol));
    REQUIRE(movedCapsule.radius() == T{2});
}

TEMPLATE_TEST_CASE("transformed: degenerate shapes stay degenerate", "[geometry][transformed]", float, double) {
    using T = TestType;
    const Transform<T> t = quarterTurn<T>();
    const Vector3<T> p{T{1}, T{2}, T{3}};

    const Segment<T> point = transformed(t, Segment<T>{p, p});
    REQUIRE(point.start == point.end);
    const Triangle<T> flat = transformed(t, Triangle<T>{p, p, p});
    REQUIRE(flat.a == flat.b);
    REQUIRE(flat.b == flat.c);
    REQUIRE(transformed(t, Sphere<T>{}).radius() == T{0});
    REQUIRE(transformed(t, Box<T>{}).halfExtents() == Vector3<T>::zero());
    const Capsule<T> capsule = transformed(t, Capsule<T>{});
    REQUIRE(capsule.segment().start == capsule.segment().end);
    REQUIRE(capsule.radius() == T{0});
}

TEMPLATE_TEST_CASE("transformed: a rotation inside the isUnit tolerance is renormalized", "[geometry][transformed]",
                   float, double) {
    using T = TestType;
    const Transform<T> unit = quarterTurn<T>();
    const T scale = T{1} + arnsf::math::sqrtEpsilon<T>() / T{4};
    const Transform<T> scaled{Quaternion<T>::fromXYZW(unit.rotation.x * scale, unit.rotation.y * scale,
                                                      unit.rotation.z * scale, unit.rotation.w * scale),
                              unit.translation};
    REQUIRE(arnsf::math::isUnit(scaled.rotation));
    // Without renormalization the point would move by about sqrt(eps) * 100.
    // With it, the two runs use q-hats that differ by <= 9u per component (two normalizations,
    // one scaling), which moves a point at distance 100 about the axis by <= 1800u; the
    // roundings of rotate and of the translation add < 1000u. Tolerance: 32 eps * 100 = 6400u.
    const Vector3<T> p{T{100}, T{0}, T{0}};
    const T tol = epsilons(T{32}) * T{100};
    const auto sphere = Sphere<T>::tryFromCenterRadius(p, T{1});
    REQUIRE(sphere);
    REQUIRE(close(transformed(scaled, *sphere).center(), transformed(unit, *sphere).center(), tol));

    const auto line = Line<T>::tryNormalizing(p, Vector3<T>::unitX());
    REQUIRE(line);
    const Line<T> moved = transformed(scaled, *line);
    REQUIRE(close(moved.origin(), transformed(unit, *line).origin(), tol));
    // A normalized vector or quaternion has a squared length within 7 eps of 1, the rounding of
    // this check included.
    REQUIRE(std::abs(arnsf::math::lengthSquared(moved.direction()) - T{1}) <= epsilons(T{8}));

    // The box rotation is normalized although both factors are only nearly unit.
    const auto box = Box<T>::tryFromPoseHalfExtents({scaled.rotation, Vector3<T>::zero()}, Vector3<T>::unitX());
    REQUIRE(box);
    const Box<T> movedBox = transformed(scaled, *box);
    REQUIRE(std::abs(arnsf::math::lengthSquared(movedBox.pose().rotation) - T{1}) <= epsilons(T{8}));
}

TEMPLATE_TEST_CASE("transformed: agrees with Transform::apply and preserves lengths (property)",
                   "[geometry][transformed]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(8501U);
    // Component ranges of 10 give norms <= 17.4, so every value is at most 3 * 17.4 < 53. Each
    // side of a comparison rounds through at most three rotations of < 40u relative error each:
    // the difference is below 240u * 53, and the tolerance is 128 eps * 53 = 256u * 53.
    const T tol = epsilons(T{128}) * T{53};
    for (int i = 0; i < 1000; ++i) {
        const Transform<T> t{arnsf_test::randomUnitQuaternion<T>(rng), arnsf_test::randomVector<T>(rng, 10.0)};
        const Vector3<T> a = arnsf_test::randomVector<T>(rng, 10.0);
        const Vector3<T> b = arnsf_test::randomVector<T>(rng, 10.0);
        const Vector3<T> c = arnsf_test::randomVector<T>(rng, 10.0);
        const Vector3<T> d = arnsf_test::randomUnitVector<T>(rng);

        const Triangle<T> triangle = transformed(t, Triangle<T>{a, b, c});
        REQUIRE(close(triangle.a, t.apply(a), tol));
        REQUIRE(close(triangle.b, t.apply(b), tol));
        REQUIRE(close(triangle.c, t.apply(c), tol));
        REQUIRE(approxEqual(arnsf::math::length(triangle.b - triangle.a), arnsf::math::length(b - a), tol, T{0}));

        const auto ray = Ray<T>::tryNormalizing(a, d);
        REQUIRE(ray);
        const Ray<T> movedRay = transformed(t, *ray);
        REQUIRE(close(movedRay.origin(), t.apply(a), tol));
        // Unit vectors: one rotation per side (< 40u each) and one normalization (< 10u), so
        // < 90u. Tolerance: 64 eps = 128u.
        REQUIRE(close(movedRay.direction(), t.rotate(ray->direction()), epsilons(T{64})));

        // A point of the moved box, given in box coordinates, is the moved point of the box.
        const auto box =
            Box<T>::tryFromPoseHalfExtents({arnsf_test::randomUnitQuaternion<T>(rng), b}, Vector3<T>{T{1}, T{2}, T{3}});
        REQUIRE(box);
        const Box<T> movedBox = transformed(t, *box);
        REQUIRE(close(movedBox.pose().apply(c), t.apply(box->pose().apply(c)), tol));
    }
}

TEMPLATE_TEST_CASE("transformed: inputs up to B_T are accepted and the result may exceed it", "[geometry][transformed]",
                   float, double) {
    using T = TestType;
    const T bound = detail::kMaxInputMagnitude<T>;
    const Vector3<T> corner{bound, T{0}, T{0}};
    const Transform<T> t{Quaternion<T>::identity(), corner};
    const Vector3<T> twice{T{2} * bound, T{0}, T{0}};

    const auto sphere = Sphere<T>::tryFromCenterRadius(corner, T{1});
    REQUIRE(sphere);
    REQUIRE(transformed(t, *sphere).center() == twice);
    REQUIRE(transformed(t, Segment<T>{corner, -corner}).start == twice);
}

// With assertions disabled a violated precondition that makes the result invalid yields the
// default value (with assertions enabled it terminates: tests/termination).
#if ARNSF_ASSERT_LEVEL == 0
TEMPLATE_TEST_CASE("transformed: invalid result falls back to the default value", "[geometry][transformed]", float,
                   double) {
    using T = TestType;
    const Transform<T> bad{Quaternion<T>::identity(), Vector3<T>{std::numeric_limits<T>::infinity(), T{0}, T{0}}};
    const Vector3<T> p{T{1}, T{2}, T{3}};

    const auto line = Line<T>::tryNormalizing(p, Vector3<T>::unitZ());
    const auto ray = Ray<T>::tryNormalizing(p, Vector3<T>::unitZ());
    const auto sphere = Sphere<T>::tryFromCenterRadius(p, T{1});
    const auto box = Box<T>::tryFromPoseHalfExtents({Quaternion<T>::identity(), p}, p);
    const auto capsule = Capsule<T>::tryFromSegmentRadius(Segment<T>{p, p}, T{1});
    REQUIRE((line && ray && sphere && box && capsule));
    REQUIRE(transformed(bad, *line) == Line<T>{});
    REQUIRE(transformed(bad, *ray) == Ray<T>{});
    REQUIRE(transformed(bad, *sphere) == Sphere<T>{});
    REQUIRE(transformed(bad, *box) == Box<T>{});
    REQUIRE(transformed(bad, *capsule) == Capsule<T>{});
}
#endif
