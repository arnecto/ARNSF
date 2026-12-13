// SPDX-License-Identifier: Apache-2.0
//
// Line, ray, segment and plane intersections with a plane (TECHNICAL_SPECIFICATION §8.5.5.4,
// §8.5.6.5, §8.5.6.8, §8.5.6.9; tests LP1 to LP3, RP1 to RP4, BC-1, BC-2, BC-7, SP1 to SP4,
// PP1 to PP6, PC-1 to PC-9, CR-1, UF2, UF3 and S-zero of §8.5.7). Also part of the contraction
// build (test FP2).
//
// The accuracy of the Plane–Plane `Line` is UNVERIFIED (§8.5.6.12; ADR-035): every tolerance used
// for it here is an estimate for these inputs, a sanity check and not a bound.

#include <arnsf/geometry/intersection.hpp>

#include "plane_access.hpp"

#include <arnsf_test/exact.hpp>
#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <type_traits>
#include <variant>

using namespace arnsf::geometry;
using arnsf::math::Vector3;
using arnsf_test::exact;
using arnsf_test::Rational;

// PP6: exact parallelism cannot be certified, so these results have no `NoIntersection`.
static_assert(!std::is_constructible_v<PlanePlaneIntersection<double>, NoIntersection>);
static_assert(!std::is_constructible_v<LinePlaneIntersection<double>, NoIntersection>);
static_assert(std::is_constructible_v<RayPlaneIntersection<double>, NoIntersection>);
static_assert(std::is_same_v<SegmentPlaneIntersection<float>, RayPlaneIntersection<float>>);
static_assert(std::is_same_v<std::variant_alternative_t<0, LinePlaneIntersection<float>>, ParallelWithinTolerance>);
static_assert(std::is_same_v<std::variant_alternative_t<0, RayPlaneIntersection<float>>, NoIntersection>);
static_assert(std::is_same_v<std::variant_alternative_t<0, PlanePlaneIntersection<float>>, ParallelWithinTolerance>);
static_assert(!noexcept(intersect(Lined{}, Planed{})));
static_assert(!noexcept(intersect(Rayd{}, Planed{})));
static_assert(!noexcept(intersect(Segmentd{}, Planed{})));
static_assert(!noexcept(intersect(Planed{}, Planed{})));

namespace {

constexpr int kBits = 200;

#ifdef ARNSF_TEST_CONTRACTION_EFFECTIVE
constexpr bool kContracted = true;
#else
constexpr bool kContracted = false;
#endif

template <class T>
inline constexpr T kEps = std::numeric_limits<T>::epsilon();

/// The unit roundoff `u = ε/2`.
template <class T>
inline constexpr T kU = std::numeric_limits<T>::epsilon() / T{2};

/// `B_T = 2^(emax − p)` (§8.5.6.3).
template <class T>
T largestInput() {
    return std::scalbn(T{1}, std::numeric_limits<T>::max_exponent - 1 - std::numeric_limits<T>::digits);
}

/// A factor other than 1 that keeps a unit vector `isUnit`: `1 + 2^-13` or `1 + 2^-28`.
template <class T>
T stretch() {
    return T{1} + std::scalbn(T{1}, std::is_same_v<T, float> ? -13 : -28);
}

template <class T>
Plane<T> plane(const Vector3<T>& normal, T distance) {
    const std::optional<Plane<T>> result = Plane<T>::tryFromNormalDistance(normal, distance);
    REQUIRE(result);
    return *result;
}

template <class T>
Line<T> line(const Vector3<T>& origin, const Vector3<T>& direction) {
    const std::optional<Line<T>> result = Line<T>::tryNormalizing(origin, direction);
    REQUIRE(result);
    return *result;
}

template <class T>
Ray<T> ray(const Vector3<T>& origin, const Vector3<T>& direction) {
    const std::optional<Ray<T>> result = Ray<T>::tryNormalizing(origin, direction);
    REQUIRE(result);
    return *result;
}

template <class Alternative, class Variant>
Alternative alternative(const Variant& result) {
    const Alternative* const value = std::get_if<Alternative>(&result);
    REQUIRE(value != nullptr);
    return *value;
}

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

ExactVector scaled(const ExactVector& v, const Rational& s) {
    return {v.x * s, v.y * s, v.z * s};
}

Rational dotExact(const ExactVector& a, const ExactVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

ExactVector crossExact(const ExactVector& a, const ExactVector& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

/// `n·x − dist`.
template <class T>
Rational heightExact(const Plane<T>& p, const ExactVector& x) {
    return dotExact(exactVector(p.normal()), x) - exact(p.distance());
}

/// The exact point of the intersection line closest to the origin, `(C × V)/‖C‖²`.
template <class T>
ExactVector exactLineOrigin(const Plane<T>& first, const Plane<T>& second) {
    const ExactVector n1 = exactVector(first.normal());
    const ExactVector n2 = exactVector(second.normal());
    const ExactVector c = crossExact(n1, n2);
    const ExactVector v = difference(scaled(n1, exact(second.distance())), scaled(n2, exact(first.distance())));
    return scaled(crossExact(c, v), Rational{1} / dotExact(c, c));
}

/// `‖computed − exact‖ ≤ estimate · ‖exact‖` for the point of the line.
template <class T>
bool isNear(const Vector3<T>& computed, const ExactVector& reference, T estimate) {
    const ExactVector error = difference(exactVector(computed), reference);
    const Rational allowed = exact(estimate);
    return dotExact(error, error) <= allowed * allowed * dotExact(reference, reference);
}

/// The values of criterion P for `x` recomputed in the operation order of §8.5.6.5.
template <class T>
struct PointValues {
    T signedDistance{};  // ŝd_s
    T allowance{};       // (2ε ⊗ (Σ̂_s ⊗ k̂)) ⊕ η (ADR-040)
    int exponent = 0;
};

template <class T>
PointValues<T> pointValues(const Plane<T>& p, const Vector3<T>& x) {
    const Vector3<T> n = p.normal();
    const T k = arnsf::geometry::detail::PlaneAccess::factor(p);
    const T m = std::fmax(std::fmax(std::abs(x.x), std::abs(x.y)), std::fmax(std::abs(x.z), std::abs(p.distance())));
    const int e = m == T{0} ? 0 : std::ilogb(m);
    const T sx = std::scalbn(x.x, -e);
    const T sy = std::scalbn(x.y, -e);
    const T sz = std::scalbn(x.z, -e);
    const T sd = ((n.x * sx + n.y * sy + n.z * sz) - std::scalbn(p.distance(), -e)) * k;
    const T sigma = (std::abs(n.x * sx) + std::abs(n.y * sy)) + std::abs(n.z * sz);
    const T eta = std::scalbn(T{1}, std::numeric_limits<T>::min_exponent - 1 - std::numeric_limits<T>::digits + 5);
    return {sd, (T{2} * kEps<T>)*(sigma * k) + eta, e};
}

/// The band of an uncertified side: `|h_E(x)| ≤ 3.6ε·Σ(x)/m + 2η·2^e` (§8.5.6.9, ADR-040).
template <class T>
void checkSideBand(const Plane<T>& p, const Vector3<T>& x) {
    const ExactVector n = exactVector(p.normal());
    const ExactVector at = exactVector(x);
    const Rational sigma = (n.x * at.x).abs() + (n.y * at.y).abs() + (n.z * at.z).abs();
    const Rational normLow = arnsf_test::sqrtLowerBound(dotExact(n, n), kBits);
    const int e = pointValues(p, x).exponent;
    const Rational eta =
        Rational{1}.timesPow2(std::numeric_limits<T>::min_exponent - 1 - std::numeric_limits<T>::digits + 5 + e);
    // Multiplied by m = ‖n‖, with the lower bound of m on the right.
    REQUIRE(heightExact(p, at).abs() <=
            Rational{36} / Rational{10} * exact(kEps<T>) * sigma + Rational{2} * eta * normLow);
}

}  // namespace

TEMPLATE_TEST_CASE("Line against a plane (LP1 to LP3)", "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const Plane<T> ground{};  // z = 0

    // LP1: parallel and off the plane. LP2: parallel and in it.
    const auto off = intersect(line(V{0, 0, 1}, V{1, 0, 0}), ground);
    REQUIRE(std::holds_alternative<ParallelWithinTolerance>(off));
    const auto in = intersect(line(V{3, -2, 0}, V{1, 1, 0}), ground);
    REQUIRE(std::holds_alternative<ContainedInPlane>(in));

    // A crossing at either sign of t, exact for these inputs.
    const Plane<T> two = plane(V{0, 0, 1}, T{2});
    const ParametricPoint<T> ahead = alternative<ParametricPoint<T>>(intersect(line(V{1, 2, 5}, V{0, 0, -1}), two));
    REQUIRE(ahead.t == T{3});
    REQUIRE(ahead.point == V{1, 2, 2});
    const ParametricPoint<T> behind = alternative<ParametricPoint<T>>(intersect(line(V{1, 2, 5}, V{0, 0, 1}), two));
    REQUIRE(behind.t == T{-3});
    REQUIRE(behind.point == V{1, 2, 2});

    // LP3: nearly parallel, within the angular tolerance, off the plane.
    const Line<T> nearly = line(V{0, 0, 1}, V{1, 0, static_cast<T>(1e-3)});
    const auto tolerant = intersect(nearly, ground, IntersectionTolerances<T>{static_cast<T>(1e-2), 0, 0});
    REQUIRE(std::holds_alternative<ParallelWithinTolerance>(tolerant));
    REQUIRE(std::holds_alternative<ParametricPoint<T>>(intersect(nearly, ground)));
    // The distance tolerance turns it into "contained".
    const auto contained = intersect(nearly, ground, IntersectionTolerances<T>{static_cast<T>(1e-2), 0, T{2}});
    REQUIRE(std::holds_alternative<ContainedInPlane>(contained));
}

TEMPLATE_TEST_CASE("Ray against a plane (RP1 to RP4, BC-1)", "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const Plane<T> ground{};

    // RP1 and BC-1: points away; the certificate of the sign branch holds.
    const Ray<T> away = ray(V{0, 0, 1}, V{0, 0, 1});
    REQUIRE(std::holds_alternative<NoIntersection>(intersect(away, ground)));
    const PointValues<T> values = pointValues(ground, away.origin());
    REQUIRE(std::abs(values.signedDistance) > values.allowance);

    REQUIRE(std::holds_alternative<ParallelWithinTolerance>(intersect(ray(V{0, 0, 1}, V{1, 0, 0}), ground)));  // RP2
    const Plane<T> tilted = plane(V{T(0.6), T(0.8), 0}, T{1});
    REQUIRE(std::holds_alternative<NoIntersection>(intersect(ray(V{5, 5, 0}, V{1, 1, 0}), tilted)));           // RP3
    REQUIRE(std::holds_alternative<ParallelWithinTolerance>(intersect(ray(V{5, 5, 0}, V{0, 0, 1}), tilted)));  // RP4
    REQUIRE(std::holds_alternative<ContainedInPlane>(intersect(ray(V{1, 1, 0}, V{1, 0, 0}), ground)));

    const ParametricPoint<T> hit = alternative<ParametricPoint<T>>(intersect(ray(V{1, 2, 5}, V{0, 0, -1}), ground));
    REQUIRE(hit.t == T{5});
    REQUIRE(hit.point == V{1, 2, 0});

    // The origin counts, with t = +0 for either direction.
    for (const T z : {T{1}, T{-1}}) {
        const ParametricPoint<T> start =
            alternative<ParametricPoint<T>>(intersect(ray(V{1, 2, 0}, V{0, 0, z}), ground));
        REQUIRE(start.t == T{0});
        REQUIRE_FALSE(std::signbit(start.t));
        REQUIRE(start.point == V{1, 2, 0});
    }
}

TEMPLATE_TEST_CASE("Ray against a plane with a height below the subnormal range (BC-2)", "[geometry][intersection]",
                   float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const T tiny = std::numeric_limits<T>::denorm_min();
    // A normal (a, −b, 0)·2^−k with few bits and 4a − 3b = 1: every product and the sum of ĥ_s are
    // exact, so the computed height is the same with and without contraction.
    constexpr bool kSingle = std::is_same_v<T, float>;
    const int k = kSingle ? 12 : 28;
    const T a = std::scalbn(static_cast<T>(kSingle ? 2458 : 161061274), -k);
    const T b = std::scalbn(static_cast<T>(kSingle ? 3277 : 214748365), -k);
    const Plane<T> tilted = plane(V{a, -b, 0}, T{0});
    const V origin{T{4} * tiny, T{3} * tiny, 0};

    // The exact height is positive and below 2^(emin − p), half the smallest subnormal.
    const Rational height = heightExact(tilted, exactVector(origin));
    REQUIRE(height.sign() > 0);
    REQUIRE(height * Rational{2} < exact(tiny));

    // Away from the plane: the sign branch.
    REQUIRE(std::holds_alternative<NoIntersection>(intersect(ray(origin, V{T(0.6), T(-0.8), 0}), tilted)));
    // Towards it: t underflows and is +0, never −0.
    const ParametricPoint<T> point =
        alternative<ParametricPoint<T>>(intersect(ray(origin, V{T(-0.6), T(0.8), 0}), tilted));
    REQUIRE(point.t == T{0});
    REQUIRE_FALSE(std::signbit(point.t));
}

TEMPLATE_TEST_CASE("Segment against a plane (SP3, SP4, S-zero)", "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const Plane<T> ground{};

    const ParametricPoint<T> middle =
        alternative<ParametricPoint<T>>(intersect(Segment<T>{V{1, 2, -1}, V{1, 2, 3}}, ground));
    REQUIRE(middle.t == T(0.25));
    REQUIRE(middle.point == V{1, 2, 0});

    // Endpoints count.
    const ParametricPoint<T> atStart =
        alternative<ParametricPoint<T>>(intersect(Segment<T>{V{1, 2, 0}, V{1, 2, 3}}, ground));
    REQUIRE(atStart.t == T{0});
    REQUIRE_FALSE(std::signbit(atStart.t));
    REQUIRE(atStart.point == V{1, 2, 0});
    const ParametricPoint<T> atEnd =
        alternative<ParametricPoint<T>>(intersect(Segment<T>{V{1, 2, 3}, V{1, 2, 0}}, ground));
    REQUIRE(atEnd.t == T{1});
    REQUIRE(atEnd.point == V{1, 2, 0});

    // SP4: crossing outside [0, 1]; parallel and off the plane; in the plane.
    REQUIRE(std::holds_alternative<NoIntersection>(intersect(Segment<T>{V{0, 0, 1}, V{1, 0, 3}}, ground)));
    REQUIRE(std::holds_alternative<NoIntersection>(intersect(Segment<T>{V{0, 0, -1}, V{1, 0, -3}}, ground)));
    REQUIRE(std::holds_alternative<ParallelWithinTolerance>(intersect(Segment<T>{V{0, 0, 1}, V{5, 5, 1}}, ground)));
    REQUIRE(std::holds_alternative<ContainedInPlane>(intersect(Segment<T>{V{0, 0, 0}, V{5, 5, 0}}, ground)));

    // SP3 and SP4: a zero-length segment is a point, never "contained". S-zero: all values zero.
    REQUIRE(std::holds_alternative<NoIntersection>(intersect(Segment<T>{V{1, 1, 1}, V{1, 1, 1}}, ground)));
    for (const V at : {V{1, 1, 0}, V{0, 0, 0}}) {
        const ParametricPoint<T> point = alternative<ParametricPoint<T>>(intersect(Segment<T>{at, at}, ground));
        REQUIRE(point.t == T{0});
        REQUIRE(point.point == at);
    }
    const auto near = intersect(Segment<T>{V{1, 1, 1}, V{1, 1, 1}}, ground, IntersectionTolerances<T>{0, 0, T{2}});
    REQUIRE(std::holds_alternative<ParametricPoint<T>>(near));
}

TEMPLATE_TEST_CASE("Segment against a plane with a small crossing angle (SP1)", "[geometry][intersection]", float,
                   double) {
    using T = TestType;
    using V = Vector3<T>;
    // A normal that is not exactly unit; the sine of the crossing angle is about twice 4ε.
    const Plane<T> ground = plane(V{0, 0, stretch<T>()}, T{0});
    const T h = T{4} * kEps<T>;
    const ParametricPoint<T> point =
        alternative<ParametricPoint<T>>(intersect(Segment<T>{V{0, 0, -h}, V{1, 0, h}}, ground));
    REQUIRE(std::abs(point.t - T(0.5)) <= T{4} * kEps<T>);
    REQUIRE(std::abs(point.point.x - T(0.5)) <= T{4} * kEps<T>);
}

TEST_CASE("Segment against a plane far from the origin with both heights zero (SP2)", "[geometry][intersection]") {
    using V = Vector3<double>;
    const double far = std::scalbn(1.0, 50);
    const double slope = 1.0e-10;  // Above 4ε, below the rounding of 2^50.
    const Planed tilted = plane(V{1, 0, slope}, far);
    const ParametricPoint<double> point =
        alternative<ParametricPoint<double>>(intersect(Segmentd{V{far, 0, 0}, V{far, 0, 1}}, tilted));
    REQUIRE(point.t == 0.0);
    REQUIRE(point.point == V{far, 0, 0});
}

// Side certificates under underflow (ADR-040; SU-2, SU-5 and SU-6 of §8.5.7).
TEMPLATE_TEST_CASE("Plane intersections with components of very different size (SU-2, SU-5, SU-6)",
                   "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    constexpr bool kSingle = std::is_same_v<T, float>;
    const T u = std::scalbn(T{1}, kSingle ? -49 : -114);
    const T big = std::scalbn(T{1}, kSingle ? 100 : 960);
    const std::optional<Plane<T>> through = Plane<T>::tryNormalizingFromPointNormal(V{0, 0, 0}, V{-3, 0, 5});
    REQUIRE(through);

    // SU-2: the segment of SU-1 against the plane; each endpoint has its own group.
    const V start{T(500.6) * u, 0, T(300.4) * u};
    const Segment<T> segment{start, V{0, big / T{2}, -big}};
    REQUIRE(heightExact(*through, exactVector(segment.start)).sign() > 0);
    REQUIRE(heightExact(*through, exactVector(segment.end)).sign() < 0);
    const ParametricPoint<T> point = alternative<ParametricPoint<T>>(intersect(segment, *through));
    REQUIRE(point.t >= T{0});
    REQUIRE(point.t <= std::numeric_limits<T>::min());

    // SU-5: the ray from the same point, moved far along the plane, crosses the plane; the
    // component along the plane sets the group's exponent, so the side is not certified.
    const Ray<T> towards = ray(V{start.x, big, start.z}, V{1, 0, -1});
    REQUIRE(heightExact(*through, exactVector(towards.origin())).sign() > 0);
    REQUIRE(dotExact(exactVector(through->normal()), exactVector(towards.direction())).sign() < 0);
    const auto missed = intersect(towards, *through);
    if (!kContracted) {
        REQUIRE(std::holds_alternative<NoIntersection>(missed));
    }
    const PointValues<T> values = pointValues(*through, towards.origin());
    REQUIRE_FALSE(std::abs(values.signedDistance) > values.allowance);
    checkSideBand(*through, towards.origin());

    // SU-6: a zero-length segment exactly on a plane is in it (G1 of criterion P).
    const std::optional<Plane<T>> tilted = Plane<T>::tryNormalizingFromPointNormal(V{0, 0, 0}, V{-1, 0, 2});
    REQUIRE(tilted);
    const V on{T{601} * u, big, T(300.5) * u};
    REQUIRE(heightExact(*tilted, exactVector(on)).sign() == 0);
    const ParametricPoint<T> found = alternative<ParametricPoint<T>>(intersect(Segment<T>{on, on}, *tilted));
    REQUIRE(found.t == T{0});
    REQUIRE(found.point == on);
}

TEMPLATE_TEST_CASE("Intersections at the ends of the range (UF2, UF3, B_T)", "[geometry][intersection]", float,
                   double) {
    using T = TestType;
    using V = Vector3<T>;
    const Plane<T> ground{};

    // UF2: a segment of length 2^emin across the plane.
    const T half = std::numeric_limits<T>::min() / T{2};
    const ParametricPoint<T> crossing =
        alternative<ParametricPoint<T>>(intersect(Segment<T>{V{0, 0, -half}, V{0, 0, half}}, ground));
    REQUIRE(crossing.t == T(0.5));
    REQUIRE(crossing.point == V{0, 0, 0});

    // UF3: subnormal coordinates exactly on, or just off, a plane through the origin.
    const T tiny = std::numeric_limits<T>::denorm_min();
    const V on{T{3} * tiny, T{5} * tiny, 0};
    REQUIRE(std::holds_alternative<ParametricPoint<T>>(intersect(Segment<T>{on, on}, ground)));
    const V above{T{3} * tiny, T{5} * tiny, tiny};
    REQUIRE(std::holds_alternative<NoIntersection>(intersect(Segment<T>{above, above}, ground)));

    // B_T: the largest coordinates and plane distance give finite results.
    const T big = largestInput<T>();
    const Plane<T> farPlane = plane(V{0, 0, 1}, -big);
    const V from{big, -big, big};
    const ParametricPoint<T> fromLine = alternative<ParametricPoint<T>>(intersect(line(from, V{1, 1, -1}), farPlane));
    REQUIRE(std::isfinite(fromLine.t));
    REQUIRE(arnsf::math::isFinite(fromLine.point));
    const ParametricPoint<T> fromRay = alternative<ParametricPoint<T>>(intersect(ray(from, V{0, 0, -1}), farPlane));
    REQUIRE(fromRay.t == T{2} * big);
    const ParametricPoint<T> fromSegment =
        alternative<ParametricPoint<T>>(intersect(Segment<T>{from, V{big, -big, -big}}, farPlane));
    REQUIRE(fromSegment.t == T{1});
}

TEMPLATE_TEST_CASE("Criteria A and P with non-unit normals (CR-1)", "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const Plane<T> ground = plane(V{0, 0, stretch<T>()}, T{0});

    const T angular = std::scalbn(T{1}, -6);
    const IntersectionTolerances<T> tolerances{angular, 0, T{1}};
    const auto withSine = [](T sine, T height) {
        return line(V{0, 0, height}, V{std::sqrt(T{1} - sine * sine), 0, sine});
    };

    // Criterion A: inside τa(1 − 32u) (deviation declared in §8.5.7) and outside the soundness bound
    // τa(1 + 12u) + 3.6ε.
    const T inside = angular * (T{1} - T{32} * kU<T>);
    const T outside = angular + T{8} * kEps<T>;
    REQUIRE(std::holds_alternative<ContainedInPlane>(intersect(withSine(inside, T{0}), ground, tolerances)));
    REQUIRE(std::holds_alternative<ParametricPoint<T>>(intersect(withSine(outside, T{0}), ground, tolerances)));

    // Criterion P: h_E is the height of the origin, whatever the length of the normal.
    const T below = T{1} - T{16} * kU<T>;
    const T beyond = T{1} + T{16} * kEps<T>;
    REQUIRE(std::holds_alternative<ContainedInPlane>(intersect(withSine(T{0}, below), ground, tolerances)));
    REQUIRE(std::holds_alternative<ParallelWithinTolerance>(intersect(withSine(T{0}, beyond), ground, tolerances)));
}

TEMPLATE_TEST_CASE("NoIntersection is certified or within its band (BC-7, Lemma BC)", "[geometry][intersection]", float,
                   double) {
    using T = TestType;
    using V = Vector3<T>;
    arnsf_test::DeterministicRng rng{20261213};
    int uncertifiedSegments = 0;
    int uncertifiedRays = 0;

    for (int i = 0; i < 400; ++i) {
        const Plane<T> p = plane(arnsf_test::randomUnitVector<T>(rng), static_cast<T>(rng.uniform(-10.0, 10.0)));
        const V somewhere = arnsf_test::randomUnitVector<T>(rng) * static_cast<T>(rng.uniform(1.0, 10.0));
        const V on = closestPoint(p, somewhere);
        const T step = kEps<T> * static_cast<T>(rng.uniform(0.25, 6.0)) * T{10};
        const V a = on + p.normal() * step;
        const V b = on + p.normal() * (T{2} * step);

        const auto segmentResult = intersect(Segment<T>{a, b}, p);
        if (std::holds_alternative<NoIntersection>(segmentResult) && !(a == b)) {
            bool certified = true;
            for (const V& x : {a, b}) {
                const PointValues<T> values = pointValues(p, x);
                if (!(std::abs(values.signedDistance) > values.allowance)) {
                    certified = false;
                    ++uncertifiedSegments;
                    checkSideBand(p, x);
                }
            }
            if (certified) {
                REQUIRE((heightExact(p, exactVector(a)) * heightExact(p, exactVector(b))).sign() > 0);
            }
        }

        const Ray<T> outward = ray(a, p.normal());
        const auto rayResult = intersect(outward, p);
        if (std::holds_alternative<NoIntersection>(rayResult)) {
            const PointValues<T> values = pointValues(p, a);
            if (std::abs(values.signedDistance) > values.allowance) {
                // Certified: the exact crossing lies behind the origin.
                const Rational s = dotExact(exactVector(p.normal()), exactVector(outward.direction()));
                REQUIRE((heightExact(p, exactVector(a)) * s).sign() > 0);
            } else {
                ++uncertifiedRays;
                checkSideBand(p, a);
            }
        }
    }
    // The inputs do reach the uncertified cases.
    REQUIRE(uncertifiedSegments > 0);
    REQUIRE(uncertifiedRays > 0);
}

TEMPLATE_TEST_CASE("Plane against plane: the line (PC-8)", "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const Plane<T> top = plane(V{0, 0, 1}, T{1});
    const Plane<T> side = plane(V{1, 0, 0}, T{2});

    // The direction follows the argument order (right-hand rule); exact for these inputs.
    const Line<T> first = alternative<Line<T>>(intersect(top, side));
    REQUIRE(first.direction() == V{0, 1, 0});
    REQUIRE(first.origin() == V{2, 0, 1});
    const Line<T> second = alternative<Line<T>>(intersect(side, top));
    REQUIRE(second.direction() == V{0, -1, 0});
    REQUIRE(second.origin() == V{2, 0, 1});

    // The zero branch of the origin.
    const Line<T> through = alternative<Line<T>>(intersect(Plane<T>{}, plane(V{1, 0, 0}, T{0})));
    REQUIRE(through.origin() == V{0, 0, 0});
    REQUIRE_FALSE(std::signbit(through.origin().x));

    // PC-8: residuals of both equations for normals that are not exactly unit (estimate).
    arnsf_test::DeterministicRng rng{8};
    for (int i = 0; i < 100; ++i) {
        const Plane<T> a =
            plane(arnsf_test::randomUnitVector<T>(rng) * stretch<T>(), static_cast<T>(rng.uniform(-10.0, 10.0)));
        const Plane<T> b = plane(arnsf_test::randomUnitVector<T>(rng), static_cast<T>(rng.uniform(-10.0, 10.0)));
        if (std::abs(arnsf::math::dot(a.normal(), b.normal())) > T(0.9)) {
            continue;
        }
        const Line<T> result = alternative<Line<T>>(intersect(a, b));
        const T scale = std::abs(a.distance()) + std::abs(b.distance()) + arnsf::math::length(result.origin());
        const Rational allowed = exact(T{16} * kEps<T> * scale);
        REQUIRE(heightExact(a, exactVector(result.origin())).abs() <= allowed);
        REQUIRE(heightExact(b, exactVector(result.origin())).abs() <= allowed);
        REQUIRE(isNear(result.origin(), exactLineOrigin(a, b), T{16} * kEps<T>));
    }
}

TEMPLATE_TEST_CASE("Plane against plane: the origin for nearly parallel planes", "[geometry][intersection]", float,
                   double) {
    using T = TestType;
    using V = Vector3<T>;
    arnsf_test::DeterministicRng rng{38};
    const bool single = std::is_same_v<T, float>;
    const T angles[] = {T{1}, static_cast<T>(1e-2), static_cast<T>(single ? 1e-4 : 1e-6),
                        static_cast<T>(single ? 1e-6 : 1e-12)};

    for (const T angle : angles) {
        int lines = 0;
        for (int i = 0; i < 100; ++i) {
            const V n1 = arnsf_test::randomUnitVector<T>(rng);
            const V other = arnsf_test::randomUnitVector<T>(rng);
            const std::optional<V> across = arnsf::math::tryNormalize(arnsf::math::cross(n1, other));
            REQUIRE(across);
            const V n2 = n1 * std::cos(angle) + *across * std::sin(angle);
            const Plane<T> a = plane(n1, static_cast<T>(rng.uniform(-10.0, 10.0)));
            const Plane<T> b = plane(n2, static_cast<T>(rng.uniform(-10.0, 10.0)));
            const auto result = intersect(a, b);
            const Line<T>* const found = std::get_if<Line<T>>(&result);
            if (found == nullptr) {
                continue;
            }
            ++lines;
            // An estimate, not a bound: the accuracy of the line is UNVERIFIED (ADR-038).
            CAPTURE(angle, i);
            REQUIRE(isNear(found->origin(), exactLineOrigin(a, b), T{16} * kEps<T>));
        }
        REQUIRE(lines > 90);
    }
}

TEST_CASE("Plane against plane far from the origin (PP1, PP2, PP5)", "[geometry][intersection]") {
    using V = Vector3<double>;
    const Planed first = plane(V{0, 0, 1}, 0.0);
    const std::optional<Planed> second = Planed::tryNormalizingFromPointNormal(V{0, 0, 1.0e-3}, V{0, 1.0e-12, 1});
    REQUIRE(second);

    // PP1: the line exists and satisfies both equations to rounding level (estimate).
    const Lined result = alternative<Lined>(intersect(first, *second));
    const double scale = std::abs(second->distance()) + arnsf::math::length(result.origin());
    REQUIRE(heightExact(first, exactVector(result.origin())).abs() <= exact(8 * kEps<double> * scale));
    REQUIRE(heightExact(*second, exactVector(result.origin())).abs() <= exact(8 * kEps<double> * scale));
    REQUIRE(isNear(result.origin(), exactLineOrigin(first, *second), 16 * kEps<double>));

    // PP2: within the angular tolerance; the exact intersection line is far away (Lemma N).
    const auto parallel = intersect(first, *second, IntersectionTolerancesd{1.0e-9, 0, 0});
    REQUIRE(std::holds_alternative<ParallelWithinTolerance>(parallel));
    const ExactVector far = exactLineOrigin(first, *second);
    REQUIRE(dotExact(far, far) >= exact(1.0e12));

    // PP5: σ ≈ 1e-17, distinct planes.
    const Planed almost = plane(V{0, 1.0e-17, 1}, 1.0e-3);
    REQUIRE(std::holds_alternative<ParallelWithinTolerance>(intersect(first, almost)));
    const ExactVector common = exactLineOrigin(first, almost);
    REQUIRE(heightExact(first, common).sign() == 0);
    REQUIRE(heightExact(almost, common).sign() == 0);
    REQUIRE(dotExact(common, common) >= exact(1.0e26));
}

TEMPLATE_TEST_CASE("Plane against plane: parallel planes (PP4, PP6, PC-3, PC-7)", "[geometry][intersection]", float,
                   double) {
    using T = TestType;
    using V = Vector3<T>;
    const Plane<T> ground{};
    const Plane<T> one = plane(V{0, 0, 1}, T{1});
    const Plane<T> two = plane(V{0, 0, 1}, T{2});

    REQUIRE(std::holds_alternative<ParallelWithinTolerance>(intersect(ground, one)));  // PP4, PP6

    // PC-3: the gap is 1; coincident only if the distance tolerance covers it.
    const auto below = intersect(one, two, IntersectionTolerances<T>{0, 0, T{1} - T{16} * kEps<T>});
    REQUIRE(std::holds_alternative<ParallelWithinTolerance>(below));
    const auto above = intersect(one, two, IntersectionTolerances<T>{0, 0, T{1} + T{16} * kEps<T>});
    REQUIRE(alternative<CoincidentPlanes>(above).sameOrientation);

    // PC-7: moving both exactly parallel planes does not change the classification.
    const Plane<T> nine = plane(V{0, 0, 1}, T{9});
    const Plane<T> ten = plane(V{0, 0, 1}, T{10});
    REQUIRE(std::holds_alternative<ParallelWithinTolerance>(intersect(nine, ten)));
    REQUIRE(std::holds_alternative<CoincidentPlanes>(intersect(nine, ten, IntersectionTolerances<T>{0, 0, T{2}})));

    // A nearly parallel pair through the origin, then moved far along y: the distance between
    // the points nearest the origin grows with the angle times the shift (Lemma J).
    const T sine = std::scalbn(T{1}, -10);
    const Plane<T> tilted = plane(V{0, sine, std::sqrt(T{1} - sine * sine)}, T{0});
    const IntersectionTolerances<T> tolerances{T{2} * sine, 0, T{1}};
    REQUIRE(std::holds_alternative<CoincidentPlanes>(intersect(ground, tilted, tolerances)));
    const T shift = std::scalbn(T{1}, 20);
    const Plane<T> moved = plane(tilted.normal(), sine * shift);
    REQUIRE(std::holds_alternative<ParallelWithinTolerance>(intersect(ground, moved, tolerances)));
}

TEMPLATE_TEST_CASE("Coincidence despite differently scaled normals (PC-1, PC-2)", "[geometry][intersection]", float,
                   double) {
    using T = TestType;
    using V = Vector3<T>;
    const T c = stretch<T>();
    // PC-1: fl(1 + 1e-10) for double; it rounds to 1 for float, which uses the stretch.
    const T first1 = std::is_same_v<T, float> ? c : static_cast<T>(1.0 + 1e-10);
    const Plane<T> unit = plane(V{1, 0, 0}, T{1});
    REQUIRE(alternative<CoincidentPlanes>(intersect(unit, plane(V{first1, 0, 0}, first1))).sameOrientation);
    REQUIRE_FALSE(alternative<CoincidentPlanes>(intersect(unit, plane(V{-first1, 0, 0}, -first1))).sameOrientation);

    // PC-2: λ·(n, d) exactly, at large, small and subnormal distances (at most B_T).
    const int top = std::numeric_limits<T>::max_exponent - 1 - std::numeric_limits<T>::digits;
    // A subnormal distance with just enough bits for λ·d to stay exact.
    const int low =
        std::numeric_limits<T>::min_exponent - std::numeric_limits<T>::digits + (std::is_same_v<T, float> ? 15 : 28);
    const int middle = std::is_same_v<T, float> ? 100 : 300;
    for (const int exponent : {-middle, -40, 40, middle, top - 1, low}) {
        const T distance = std::scalbn(T{1}, exponent);
        for (const T lambda : {c, -c}) {
            const Plane<T> first = plane(V{0, -1, 0}, distance);
            const Plane<T> second = plane(V{0, -lambda, 0}, lambda * distance);
            REQUIRE(exact(second.distance()) == exact(lambda) * exact(distance));
            const CoincidentPlanes result = alternative<CoincidentPlanes>(intersect(first, second));
            REQUIRE(result.sameOrientation == (lambda > T{0}));
        }
    }
}

TEMPLATE_TEST_CASE("Plane against plane: angular threshold and orientation (PC-4, PC-6)", "[geometry][intersection]",
                   float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const Plane<T> ground{};
    const auto tiltedBy = [](T sine, T side) { return plane(V{0, sine, side * std::sqrt(T{1} - sine * sine)}, T{0}); };

    const T angular = std::scalbn(T{1}, -6);
    const IntersectionTolerances<T> tolerances{angular, 0, 0};
    const auto inside = intersect(ground, tiltedBy(angular * (T{1} - T{32} * kU<T>), T{1}), tolerances);
    REQUIRE(std::holds_alternative<CoincidentPlanes>(inside));
    const auto outside = intersect(ground, tiltedBy(angular + T{8} * kEps<T>, T{1}), tolerances);
    REQUIRE(std::holds_alternative<Line<T>>(outside));

    // PC-6: τa = ½ and planes at 29°.
    const IntersectionTolerances<T> half{T(0.5), 0, 0};
    const T sine = std::sin(static_cast<T>(29.0 * 3.14159265358979323846 / 180.0));
    REQUIRE(alternative<CoincidentPlanes>(intersect(ground, tiltedBy(sine, T{1}), half)).sameOrientation);
    REQUIRE_FALSE(alternative<CoincidentPlanes>(intersect(ground, tiltedBy(sine, T{-1}), half)).sameOrientation);
}

TEMPLATE_TEST_CASE("Plane against plane: extreme distances (PC-5, PP3)", "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const T big = largestInput<T>();
    const T tiny = std::numeric_limits<T>::denorm_min();
    const auto ground = [](T distance) { return plane(V{0, 0, 1}, distance); };

    REQUIRE(std::holds_alternative<CoincidentPlanes>(intersect(ground(T{0}), ground(T{0}))));
    REQUIRE(std::holds_alternative<ParallelWithinTolerance>(intersect(ground(T{0}), ground(tiny))));
    REQUIRE(std::holds_alternative<ParallelWithinTolerance>(intersect(ground(big), ground(-big))));
    REQUIRE(std::holds_alternative<CoincidentPlanes>(intersect(ground(big), ground(big))));
    const int spread = std::is_same_v<T, float> ? 50 : 500;
    REQUIRE(std::holds_alternative<ParallelWithinTolerance>(
        intersect(ground(std::scalbn(T{1}, -spread)), ground(std::scalbn(T{1}, spread)))));
    // A huge distance tolerance overflows to +∞ after scaling, which is then correct.
    const IntersectionTolerances<T> wide{0, 0, std::numeric_limits<T>::max()};
    REQUIRE(std::holds_alternative<CoincidentPlanes>(intersect(ground(tiny), ground(T{2} * tiny), wide)));

    // PP3: the largest distances and a sine just above the parallel threshold (P-S: 3.5ε).
    const T sine = T{4} * kEps<T>;
    const Plane<T> tilted = plane(V{0, sine, 1}, -big);
    const Line<T> result = alternative<Line<T>>(intersect(ground(big), tilted));
    REQUIRE(arnsf::math::isFinite(result.origin()));
    REQUIRE(isNear(result.origin(), exactLineOrigin(ground(big), tilted), T{16} * kEps<T>));
}

TEMPLATE_TEST_CASE("Plane against plane is deterministic (PC-9)", "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const Plane<T> a = plane(V{T(0.6), T(0.8), 0}, T(1.25));
    const Plane<T> b = plane(V{0, T(0.6), T(0.8)}, T(-3.5));
    const auto bits = [](const Line<T>& result) {
        using Bits = std::conditional_t<std::is_same_v<T, float>, std::uint32_t, std::uint64_t>;
        const V o = result.origin();
        const V d = result.direction();
        return std::array<Bits, 6>{std::bit_cast<Bits>(o.x), std::bit_cast<Bits>(o.y), std::bit_cast<Bits>(o.z),
                                   std::bit_cast<Bits>(d.x), std::bit_cast<Bits>(d.y), std::bit_cast<Bits>(d.z)};
    };
    REQUIRE(bits(alternative<Line<T>>(intersect(a, b))) == bits(alternative<Line<T>>(intersect(a, b))));
}

TEMPLATE_TEST_CASE("std::fma is correctly rounded on these inputs (FA3, ADR-038)", "[geometry][intersection]", float,
                   double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng{3};
    for (int i = 0; i < 2000; ++i) {
        const volatile T a = static_cast<T>(rng.uniform(-2.0, 2.0));
        const volatile T b = static_cast<T>(rng.uniform(-2.0, 2.0));
        // Half of the cases cancel almost completely.
        const volatile T c = i % 2 == 0 ? static_cast<T>(rng.uniform(-2.0, 2.0)) : static_cast<T>(-(a * b));
        const T computed = std::fma(a, b, c);
        const Rational value = exact(a) * exact(b) + exact(c);
        const Rational error = (value - exact(computed)).abs();
        for (const T toward : {std::numeric_limits<T>::infinity(), -std::numeric_limits<T>::infinity()}) {
            REQUIRE(error <= (value - exact(std::nextafter(computed, toward))).abs());
        }
    }
}
