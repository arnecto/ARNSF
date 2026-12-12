// SPDX-License-Identifier: Apache-2.0
//
// Primitive types: construction, validity and invariants (TECHNICAL_SPECIFICATION §8.5.3,
// §8.5.4).

#include <arnsf/geometry/box.hpp>
#include <arnsf/geometry/capsule.hpp>
#include <arnsf/geometry/line.hpp>
#include <arnsf/geometry/ray.hpp>
#include <arnsf/geometry/segment.hpp>
#include <arnsf/geometry/sphere.hpp>
#include <arnsf/geometry/triangle.hpp>

#include <arnsf_test/math_helpers.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <limits>
#include <type_traits>

using namespace arnsf::geometry;
using arnsf::math::approxEqual;
using arnsf::math::Quaternion;
using arnsf::math::Transform;
using arnsf::math::Vector3;
using arnsf_test::epsilons;

// Validated types cannot be built from their members; aggregates can.
static_assert(!std::is_constructible_v<Lined, Vector3<double>, Vector3<double>>);
static_assert(!std::is_constructible_v<Rayd, Vector3<double>, Vector3<double>>);
static_assert(!std::is_constructible_v<Sphered, Vector3<double>, double>);
static_assert(!std::is_constructible_v<Boxd, Transform<double>, Vector3<double>>);
static_assert(!std::is_constructible_v<Capsuled, Segmentd, double>);
static_assert(std::is_aggregate_v<Segmentf> && std::is_aggregate_v<Trianglef>);
static_assert(std::is_trivially_copyable_v<Boxf> && std::is_standard_layout_v<Boxf>);
static_assert(std::is_trivially_copyable_v<Capsulef> && std::is_standard_layout_v<Capsulef>);

// Factories and isValid have wide contracts.
static_assert(noexcept(Lined::tryNormalizing({}, {})));
static_assert(noexcept(Lined::tryNormalizing({}, {}, 0.0)));
static_assert(noexcept(Lined::tryFromPoints({}, {})));
static_assert(noexcept(Rayd::tryFromPoints({}, {})));
static_assert(noexcept(Sphered::tryFromCenterRadius({}, 0.0)));
static_assert(noexcept(Boxd::tryFromPoseHalfExtents({}, {})));
static_assert(noexcept(Capsuled::tryFromSegmentRadius({}, 0.0)));
static_assert(noexcept(isValid(Segmentd{})) && noexcept(isValid(Triangled{})));

namespace {

template <class T>
inline constexpr T kInf = std::numeric_limits<T>::infinity();
template <class T>
inline constexpr T kNaN = std::numeric_limits<T>::quiet_NaN();

/// `v` with component `i` replaced.
template <class T>
Vector3<T> withComponent(Vector3<T> v, int i, T value) {
    (i == 0 ? v.x : i == 1 ? v.y : v.z) = value;
    return v;
}

template <class T>
bool isUnitVector(const Vector3<T>& v) {
    return std::abs(arnsf::math::lengthSquared(v) - T{1}) <= epsilons(T{8});
}

/// `Line` and `Ray` share their factory rules.
template <class Primitive, class T>
void checkDirectedFactories() {
    const Vector3<T> o{T{1}, T{2}, T{3}};
    const Primitive dflt;
    REQUIRE(dflt.origin() == Vector3<T>::zero());
    REQUIRE(dflt.direction() == Vector3<T>::unitX());
    REQUIRE(isValid(dflt));

    const auto p = Primitive::tryNormalizing(o, Vector3<T>{T{0}, T{3}, T{4}});
    REQUIRE(p);
    REQUIRE(p->origin() == o);
    REQUIRE(approxEqual(p->direction(), Vector3<T>{T{0}, T(0.6), T(0.8)}, epsilons(T{2}), T{0}));
    REQUIRE(Primitive{*p} == *p);
    REQUIRE(*p != dflt);

    // Tiny (subnormal) and huge finite directions normalize.
    for (const T scale : {std::numeric_limits<T>::denorm_min(), std::numeric_limits<T>::max()}) {
        const auto extreme = Primitive::tryNormalizing(o, Vector3<T>{scale, scale, T{0}});
        REQUIRE(extreme);
        REQUIRE(isUnitVector(extreme->direction()));
    }

    REQUIRE_FALSE(Primitive::tryNormalizing(o, Vector3<T>::zero()));
    REQUIRE_FALSE(Primitive::tryNormalizing(o, Vector3<T>{T(-0.0), T(-0.0), T(-0.0)}));
    for (int i = 0; i < 3; ++i) {
        for (const T bad : {kInf<T>, -kInf<T>, kNaN<T>}) {
            REQUIRE_FALSE(Primitive::tryNormalizing(withComponent(o, i, bad), Vector3<T>::unitZ()));
            REQUIRE_FALSE(Primitive::tryNormalizing(o, withComponent(Vector3<T>::unitZ(), i, bad)));
            REQUIRE_FALSE(Primitive::tryNormalizing(withComponent(o, i, bad), Vector3<T>::unitZ(), T{0}));
            REQUIRE_FALSE(Primitive::tryNormalizing(o, withComponent(Vector3<T>::unitZ(), i, bad), T{0}));
            REQUIRE_FALSE(Primitive::tryFromPoints(withComponent(o, i, bad), Vector3<T>::zero()));
            REQUIRE_FALSE(Primitive::tryFromPoints(o, withComponent(Vector3<T>::zero(), i, bad)));
        }
    }

    // minLength is absolute: below and equal to the length succeed, above fails.
    const Vector3<T> five{T{3}, T{0}, T{4}};
    REQUIRE(Primitive::tryNormalizing(o, five, T{4}));
    REQUIRE(Primitive::tryNormalizing(o, five, T{5}));
    REQUIRE_FALSE(Primitive::tryNormalizing(o, five, T{6}));
    REQUIRE_FALSE(Primitive::tryNormalizing(o, Vector3<T>::zero(), T{0}));

    const auto through = Primitive::tryFromPoints(o, Vector3<T>{T{1}, T{2}, T{7}});
    REQUIRE(through);
    REQUIRE(through->origin() == o);
    REQUIRE(through->direction() == Vector3<T>::unitZ());
    REQUIRE_FALSE(Primitive::tryFromPoints(o, o));
    REQUIRE_FALSE(Primitive::tryFromPoints(Vector3<T>::zero(), Vector3<T>{T(-0.0), T{0}, T{0}}));

    // The difference of two finite points overflows; the direction is still found.
    const T big = std::numeric_limits<T>::max();
    const auto wide = Primitive::tryFromPoints(Vector3<T>{-big, T{1}, T{0}}, Vector3<T>{big, T{1}, T{0}});
    REQUIRE(wide);
    REQUIRE(wide->direction() == Vector3<T>::unitX());
}

}  // namespace

TEMPLATE_TEST_CASE("Line and Ray: construction", "[geometry][line][ray]", float, double) {
    checkDirectedFactories<Line<TestType>, TestType>();
    checkDirectedFactories<Ray<TestType>, TestType>();
}

TEMPLATE_TEST_CASE("Segment and Triangle: aggregates and isValid", "[geometry][segment][triangle]", float, double) {
    using T = TestType;
    const Vector3<T> p{T{1}, T{2}, T{3}};
    const Vector3<T> q{T{4}, T{5}, T{6}};
    const Vector3<T> r{T{7}, T{8}, T{10}};

    const Segment<T> segment{p, q};
    REQUIRE(segment.start == p);
    REQUIRE(segment.end == q);
    REQUIRE(isValid(segment));
    REQUIRE(isValid(Segment<T>{p, p}));  // A point.
    REQUIRE(Segment<T>{}.start == Vector3<T>::zero());
    REQUIRE(Segment<T>{}.end == Vector3<T>::zero());
    REQUIRE(segment != Segment<T>{q, p});

    const Triangle<T> triangle{p, q, r};
    REQUIRE(triangle.a == p);
    REQUIRE(triangle.b == q);
    REQUIRE(triangle.c == r);
    REQUIRE(isValid(triangle));
    REQUIRE(isValid(Triangle<T>{p, p, p}));  // Zero area.
    REQUIRE(triangle != Triangle<T>{p, r, q});

    for (int i = 0; i < 3; ++i) {
        for (const T bad : {kInf<T>, -kInf<T>, kNaN<T>}) {
            REQUIRE_FALSE(isValid(Segment<T>{withComponent(p, i, bad), q}));
            REQUIRE_FALSE(isValid(Segment<T>{p, withComponent(q, i, bad)}));
            REQUIRE_FALSE(isValid(Triangle<T>{withComponent(p, i, bad), q, r}));
            REQUIRE_FALSE(isValid(Triangle<T>{p, withComponent(q, i, bad), r}));
            REQUIRE_FALSE(isValid(Triangle<T>{p, q, withComponent(r, i, bad)}));
        }
    }
}

TEMPLATE_TEST_CASE("Sphere: construction", "[geometry][sphere]", float, double) {
    using T = TestType;
    const Vector3<T> c{T{1}, T{2}, T{3}};
    const Sphere<T> dflt;
    REQUIRE(dflt.center() == Vector3<T>::zero());
    REQUIRE(dflt.radius() == T{0});
    REQUIRE(isValid(dflt));

    const auto s = Sphere<T>::tryFromCenterRadius(c, T{2});
    REQUIRE(s);
    REQUIRE(s->center() == c);
    REQUIRE(s->radius() == T{2});
    REQUIRE(*s != dflt);
    REQUIRE(Sphere<T>::tryFromCenterRadius(c, T{0}));
    REQUIRE(Sphere<T>::tryFromCenterRadius(c, T(-0.0)));

    REQUIRE_FALSE(Sphere<T>::tryFromCenterRadius(c, T{-1}));
    REQUIRE_FALSE(Sphere<T>::tryFromCenterRadius(c, -std::numeric_limits<T>::denorm_min()));
    for (const T bad : {kInf<T>, -kInf<T>, kNaN<T>}) {
        REQUIRE_FALSE(Sphere<T>::tryFromCenterRadius(c, bad));
        for (int i = 0; i < 3; ++i) {
            REQUIRE_FALSE(Sphere<T>::tryFromCenterRadius(withComponent(c, i, bad), T{1}));
        }
    }
}

TEMPLATE_TEST_CASE("Box: construction", "[geometry][box]", float, double) {
    using T = TestType;
    const Vector3<T> h{T{1}, T{2}, T{3}};
    const Box<T> dflt;
    REQUIRE(dflt.pose() == Transform<T>::identity());
    REQUIRE(dflt.halfExtents() == Vector3<T>::zero());
    REQUIRE(isValid(dflt));

    const Transform<T> pose{Quaternion<T>::fromXYZW(T{0}, T{0}, T{1}, T{0}), Vector3<T>{T{4}, T{5}, T{6}}};
    const auto box = Box<T>::tryFromPoseHalfExtents(pose, h);
    REQUIRE(box);
    REQUIRE(box->pose() == pose);
    REQUIRE(box->halfExtents() == h);
    REQUIRE(*box != dflt);
    // One, two or three zero extents are valid, including -0.
    REQUIRE(Box<T>::tryFromPoseHalfExtents(pose, Vector3<T>{T{1}, T{1}, T{0}}));
    REQUIRE(Box<T>::tryFromPoseHalfExtents(pose, Vector3<T>{T{1}, T{0}, T{0}}));
    REQUIRE(Box<T>::tryFromPoseHalfExtents(pose, Vector3<T>{T(-0.0), T{0}, T{0}}));

    // A rotation inside the isUnit tolerance is accepted and stored as given.
    const T nearlyOne = T{1} + arnsf::math::sqrtEpsilon<T>() / T{4};
    const Transform<T> nearUnit{Quaternion<T>::fromXYZW(T{0}, T{0}, T{0}, nearlyOne), Vector3<T>::zero()};
    const auto kept = Box<T>::tryFromPoseHalfExtents(nearUnit, h);
    REQUIRE(kept);
    REQUIRE(kept->pose().rotation.w == nearlyOne);

    // Outside the tolerance, or zero: rejected, not normalized.
    for (const T w : {T{2}, T{0}, T{1} + arnsf::math::sqrtEpsilon<T>()}) {
        const Transform<T> bad{Quaternion<T>::fromXYZW(T{0}, T{0}, T{0}, w), Vector3<T>::zero()};
        REQUIRE_FALSE(Box<T>::tryFromPoseHalfExtents(bad, h));
    }

    for (int i = 0; i < 3; ++i) {
        REQUIRE_FALSE(Box<T>::tryFromPoseHalfExtents(pose, withComponent(h, i, T{-1})));
        for (const T bad : {kInf<T>, -kInf<T>, kNaN<T>}) {
            REQUIRE_FALSE(Box<T>::tryFromPoseHalfExtents(pose, withComponent(h, i, bad)));
            const Transform<T> badTranslation{pose.rotation, withComponent(pose.translation, i, bad)};
            REQUIRE_FALSE(Box<T>::tryFromPoseHalfExtents(badTranslation, h));
        }
    }
    for (const T bad : {kInf<T>, -kInf<T>, kNaN<T>}) {
        const Transform<T> badRotation{Quaternion<T>::fromXYZW(bad, T{0}, T{0}, T{1}), pose.translation};
        REQUIRE_FALSE(Box<T>::tryFromPoseHalfExtents(badRotation, h));
    }
}

TEMPLATE_TEST_CASE("Capsule: construction", "[geometry][capsule]", float, double) {
    using T = TestType;
    const Segment<T> segment{{T{1}, T{2}, T{3}}, {T{4}, T{5}, T{6}}};
    const Capsule<T> dflt;
    REQUIRE(dflt.segment() == Segment<T>{});
    REQUIRE(dflt.radius() == T{0});
    REQUIRE(isValid(dflt));

    const auto capsule = Capsule<T>::tryFromSegmentRadius(segment, T{2});
    REQUIRE(capsule);
    REQUIRE(capsule->segment() == segment);
    REQUIRE(capsule->radius() == T{2});
    REQUIRE(*capsule != dflt);
    REQUIRE(Capsule<T>::tryFromSegmentRadius(Segment<T>{segment.start, segment.start}, T{1}));
    REQUIRE(Capsule<T>::tryFromSegmentRadius(segment, T{0}));
    REQUIRE(Capsule<T>::tryFromSegmentRadius(Segment<T>{}, T(-0.0)));

    REQUIRE_FALSE(Capsule<T>::tryFromSegmentRadius(segment, T{-1}));
    for (const T bad : {kInf<T>, -kInf<T>, kNaN<T>}) {
        REQUIRE_FALSE(Capsule<T>::tryFromSegmentRadius(segment, bad));
        for (int i = 0; i < 3; ++i) {
            REQUIRE_FALSE(
                Capsule<T>::tryFromSegmentRadius(Segment<T>{withComponent(segment.start, i, bad), segment.end}, T{1}));
            REQUIRE_FALSE(
                Capsule<T>::tryFromSegmentRadius(Segment<T>{segment.start, withComponent(segment.end, i, bad)}, T{1}));
        }
    }
}
