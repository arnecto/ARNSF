// SPDX-License-Identifier: Apache-2.0
//
// The rigid-motion property of TECHNICAL_SPECIFICATION §8.5.7 for the plane intersections, tryNormal,
// isDegenerate and tryBarycentric, on the rigid motions that the operations follow exactly: the
// identity and the half-turns about the coordinate axes, whose quaternions have the components 0
// and ±1, so that `transformed` only changes the signs of coordinates, with translations that round
// no coordinate (checked in exact arithmetic, as in SS-17(a)). Every operation tested here gives a
// result that changes only by the same signs when the signs of its input coordinates change: the
// quantities it compares are invariant, rounding to nearest is symmetric, and the product of the
// three signs is +1, so a cross product changes sign like a vector. This holds with FMA contraction
// too (test FP2). The expected results therefore follow exactly from the specified operation
// sequence, and no tolerance is used (§8.5.7).
//
// Under a translation some intermediate quantities do change (the group exponent and the allowances
// of the in-plane test, criterion P, and of the coincidence test, COIN). The compared heights and
// plane-distance differences stay exact multiples of the grid step, so a nonzero one is at least one
// step. The decisions agree only because those allowances stay below that step: for `float` (step 1)
// this needs coordinates up to about 2^21, and the translations here reach 2^20. Larger translations
// or a finer grid need this margin checked again.
//
// Not covered: quarter turns and general rotations, whose quaternion components are rounded. They
// need a tolerance, and none is approved (the accuracy of `transformed` is UNVERIFIED, §8.5.5.6).
// With a translation, only inputs whose results the motion moves exactly are used: lines, rays and
// planes along the coordinate axes, points on a dyadic grid and segments that cross a plane at a
// dyadic parameter. The Plane–Plane line origin is the point nearest the frame origin, so under a
// translation only its position across the line is compared.
//
// In the contraction build (FP2), an inlined function may be contracted differently at each place
// it is inlined (seen with Clang). So lines and rays are made through one non-inlined call of their
// factory, and their directions are the ones that call keeps unchanged. `transformed` of a plane,
// line or ray with a general direction is not compared with the moved primitive there, since
// inside `transformed` the length and the normalization may round differently (seen with Clang: a
// plane distance one ulp apart). The queries are still compared on the exactly moved primitives.

#include <arnsf/geometry/intersection.hpp>
#include <arnsf/geometry/line.hpp>
#include <arnsf/geometry/plane.hpp>
#include <arnsf/geometry/ray.hpp>
#include <arnsf/geometry/segment.hpp>
#include <arnsf/geometry/triangle.hpp>

#include <arnsf_test/exact.hpp>
#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <type_traits>
#include <variant>
#include <vector>

using namespace arnsf::geometry;
using arnsf::math::Quaternion;
using arnsf::math::Transform;
using arnsf::math::Vector3;
using arnsf_test::exact;
using arnsf_test::Rational;

namespace {

#ifdef ARNSF_TEST_CONTRACTION_EFFECTIVE
constexpr bool kContracted = true;
#else
constexpr bool kContracted = false;
#endif

/// Whether `transformed` of a general plane, line or ray is compared (see above).
constexpr bool kCompareGeneral = !kContracted;

/// A rigid motion that changes the signs of coordinates by `sign` and then translates.
template <class T>
struct Motion {
    Transform<T> transform;
    Vector3<T> sign;
};

/// The identity and the three half-turns about the coordinate axes (quaternion x, y, z, w).
template <class T>
std::array<Motion<T>, 4> halfTurns() {
    return {{
        {{Quaternion<T>::identity(), {}}, {T{1}, T{1}, T{1}}},
        {{Quaternion<T>::fromXYZW(T{1}, T{0}, T{0}, T{0}), {}}, {T{1}, T{-1}, T{-1}}},
        {{Quaternion<T>::fromXYZW(T{0}, T{1}, T{0}, T{0}), {}}, {T{-1}, T{1}, T{-1}}},
        {{Quaternion<T>::fromXYZW(T{0}, T{0}, T{1}, T{0}), {}}, {T{-1}, T{-1}, T{1}}},
    }};
}

/// The half-turns combined with the translations of SS-17(a).
template <class T>
std::vector<Motion<T>> halfTurnsWithTranslations() {
    const std::array<Vector3<T>, 4> translations{{
        {T{0}, T{0}, T{0}},
        {T{8}, T{-16}, T{32}},
        {T{1024}, T{1024}, T{-1024}},
        {T{-1048576}, T{0}, T{1048576}},
    }};
    std::vector<Motion<T>> motions;
    for (const Motion<T>& turn : halfTurns<T>()) {
        for (const Vector3<T>& translation : translations) {
            motions.push_back({{turn.transform.rotation, translation}, turn.sign});
        }
    }
    return motions;
}

template <class T>
Vector3<T> withSigns(const Vector3<T>& sign, const Vector3<T>& v) {
    return {sign.x * v.x, sign.y * v.y, sign.z * v.z};
}

/// `sign ⊙ p + translation`; fails if a coordinate is rounded.
template <class T>
Vector3<T> moved(const Motion<T>& motion, const Vector3<T>& p) {
    const Vector3<T> s = withSigns(motion.sign, p);
    const Vector3<T> t = motion.transform.translation;
    const Vector3<T> result{s.x + t.x, s.y + t.y, s.z + t.z};
    REQUIRE(exact(result.x) == exact(s.x) + exact(t.x));
    REQUIRE(exact(result.y) == exact(s.y) + exact(t.y));
    REQUIRE(exact(result.z) == exact(s.z) + exact(t.z));
    return result;
}

/// `P::tryNormalizing(origin, direction)` for `Line` or `Ray`, called through a pointer that the
/// compiler cannot see through, so that every call runs the same code: in the contraction build an
/// inlined call may be contracted differently at each place it is inlined.
template <class P, class T>
std::optional<P> normalizing(const Vector3<T>& origin, const Vector3<T>& direction) {
    using Factory = std::optional<P> (*)(const Vector3<T>&, const Vector3<T>&) noexcept;
    static Factory volatile factory = &P::tryNormalizing;
    return factory(origin, direction);
}

/// A unit vector that the factory of `P` (`math::tryNormalize` for `Plane`) returns unchanged,
/// reached by normalizing `v` again a few times; `transformed` keeps such a direction up to the
/// signs. `nullopt` if none is reached.
template <class P, class T>
std::optional<Vector3<T>> fixedDirection(Vector3<T> v) {
    for (int i = 0; i < 4; ++i) {
        std::optional<Vector3<T>> next;
        if constexpr (std::is_same_v<P, Plane<T>>) {
            next = arnsf::math::tryNormalize(v);
        } else if (const std::optional<P> made = normalizing<P>(Vector3<T>::zero(), v)) {
            next = made->direction();
        }
        if (!next) {
            return std::nullopt;
        }
        if (*next == v) {
            return v;
        }
        v = *next;
    }
    return std::nullopt;
}

/// A fixed direction for `P`. Its length is exactly 1 too, so that `transformed` also keeps a
/// plane distance (not needed, and not reached for `Line` and `Ray`, in the contraction build).
template <class P, class T>
Vector3<T> stableUnit(arnsf_test::DeterministicRng& rng) {
    std::optional<Vector3<T>> found;
    for (int attempt = 0; attempt < 64 && !found; ++attempt) {
        const std::optional<Vector3<T>> unit = fixedDirection<Plane<T>>(arnsf_test::randomUnitVector<T>(rng));
        if (unit && arnsf::math::length(*unit) == T{1}) {
            found = fixedDirection<P>(*unit);
        }
    }
    REQUIRE(found);  // A stable unit vector.
    return *found;
}

template <class T>
Plane<T> plane(const Vector3<T>& normal, T distance) {
    const std::optional<Plane<T>> result = Plane<T>::tryFromNormalDistance(normal, distance);
    REQUIRE(result);
    return *result;
}

template <class T>
Line<T> line(const Vector3<T>& origin, const Vector3<T>& direction) {
    const std::optional<Line<T>> result = normalizing<Line<T>>(origin, direction);
    REQUIRE(result);
    REQUIRE(result->direction() == direction);  // Only stable unit vectors are used.
    return *result;
}

template <class T>
Ray<T> ray(const Vector3<T>& origin, const Vector3<T>& direction) {
    const std::optional<Ray<T>> result = normalizing<Ray<T>>(origin, direction);
    REQUIRE(result);
    REQUIRE(result->direction() == direction);
    return *result;
}

/// The moved primitives; `transformed` of each is exactly the moved primitive (where `compare`).
template <class T>
Plane<T> movedPlane(const Motion<T>& motion, const Plane<T>& inB, bool compare = true) {
    const Vector3<T> normal = withSigns(motion.sign, inB.normal());
    const T shift = arnsf::math::dot(normal, motion.transform.translation);
    const T distance = inB.distance() + shift;
    REQUIRE(exact(distance) == exact(inB.distance()) + exact(shift));
    const Plane<T> expected = plane(normal, distance);
    if (compare) {
        const Plane<T> result = transformed(motion.transform, inB);
        REQUIRE(result.normal() == expected.normal());
        REQUIRE(result.distance() == expected.distance());
        REQUIRE(result == expected);
    }
    return expected;
}

template <class T>
Line<T> movedLine(const Motion<T>& motion, const Line<T>& inB, bool compare = true) {
    const Line<T> expected = line(moved(motion, inB.origin()), withSigns(motion.sign, inB.direction()));
    REQUIRE((!compare || transformed(motion.transform, inB) == expected));
    return expected;
}

template <class T>
Ray<T> movedRay(const Motion<T>& motion, const Ray<T>& inB, bool compare = true) {
    const Ray<T> expected = ray(moved(motion, inB.origin()), withSigns(motion.sign, inB.direction()));
    REQUIRE((!compare || transformed(motion.transform, inB) == expected));
    return expected;
}

template <class T>
Segment<T> movedSegment(const Motion<T>& motion, const Segment<T>& inB) {
    const Segment<T> expected{moved(motion, inB.start), moved(motion, inB.end)};
    REQUIRE(transformed(motion.transform, inB) == expected);
    return expected;
}

template <class T>
Triangle<T> movedTriangle(const Motion<T>& motion, const Triangle<T>& inB) {
    const Triangle<T> expected{moved(motion, inB.a), moved(motion, inB.b), moved(motion, inB.c)};
    REQUIRE(transformed(motion.transform, inB) == expected);
    return expected;
}

/// The same alternative; a point moves with the motion and keeps its parameter.
template <class T, class Result>
void requireMoved(const Motion<T>& motion, const Result& before, const Result& after) {
    REQUIRE(before.index() == after.index());
    if (const auto* point = std::get_if<ParametricPoint<T>>(&before)) {
        const auto& result = std::get<ParametricPoint<T>>(after);
        REQUIRE(result.t == point->t);
        REQUIRE(result.point == moved(motion, point->point));
    }
}

/// The same alternative; a line keeps its direction up to the signs and, under a translation, its
/// position across the line (its origin is the point nearest the frame origin).
template <class T>
void requireMovedPlanes(const Motion<T>& motion, const PlanePlaneIntersection<T>& before,
                        const PlanePlaneIntersection<T>& after) {
    REQUIRE(before.index() == after.index());
    if (const auto* coincident = std::get_if<CoincidentPlanes>(&before)) {
        REQUIRE(std::get<CoincidentPlanes>(after).sameOrientation == coincident->sameOrientation);
    }
    if (const auto* result = std::get_if<Line<T>>(&before)) {
        const auto& lineA = std::get<Line<T>>(after);
        REQUIRE(lineA.direction() == withSigns(motion.sign, result->direction()));
        if (motion.transform.translation == Vector3<T>::zero()) {
            REQUIRE(lineA.origin() == withSigns(motion.sign, result->origin()));
        } else {
            // Axis-aligned planes only: the direction is a coordinate axis, and that coordinate of
            // the origin is 0.
            Vector3<T> expected = moved(motion, result->origin());
            const Vector3<T> d = result->direction();
            expected = {d.x == T{0} ? expected.x : T{0}, d.y == T{0} ? expected.y : T{0},
                        d.z == T{0} ? expected.z : T{0}};
            REQUIRE(lineA.origin() == expected);
        }
    }
}

/// A coordinate on the dyadic grid `k · 2^g`, `|k| ≤ 512·scale`: integers for `float`, multiples
/// of 2^−20 for `double`. With the translations above every sum is exact.
template <class T>
T gridValue(arnsf_test::DeterministicRng& rng, int scale) {
    const int step = std::is_same_v<T, float> ? 0 : -20;
    const auto k = static_cast<std::int64_t>(rng.uniformInt(1025)) - 512;
    return std::scalbn(static_cast<T>(k * scale), step);
}

template <class T>
Vector3<T> gridPoint(arnsf_test::DeterministicRng& rng, int scale = 1) {
    return {gridValue<T>(rng, scale), gridValue<T>(rng, scale), gridValue<T>(rng, scale)};
}

/// One of ±X, ±Y, ±Z.
template <class T>
Vector3<T> axis(arnsf_test::DeterministicRng& rng) {
    Vector3<T> v{};
    const T value = rng.uniformInt(2) == 0 ? T{1} : T{-1};
    switch (rng.uniformInt(3)) {
    case 0: v.x = value; break;
    case 1: v.y = value; break;
    default: v.z = value; break;
    }
    return v;
}

/// The coordinate of `p` along the axis `n` (one of ±X, ±Y, ±Z), with the sign of `n`.
template <class T>
T along(const Vector3<T>& n, const Vector3<T>& p) {
    return n.x * p.x + n.y * p.y + n.z * p.z;
}

}  // namespace

TEMPLATE_TEST_CASE("Rigid motion: line, ray and segment against a plane under half-turns", "[geometry][rigid]", float,
                   double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(0x7001);
    const IntersectionTolerances<T> loose{T(1e-3), T{0}, T(1e-3)};
    int inPlaneLines = 0;
    for (int i = 0; i < 100; ++i) {
        const Plane<T> p = plane(stableUnit<Plane<T>, T>(rng), T(rng.uniform(-10.0, 10.0)));
        const Line<T> l = line(arnsf_test::randomVector<T>(rng, 10.0), stableUnit<Line<T>, T>(rng));
        const Ray<T> r = ray(arnsf_test::randomVector<T>(rng, 10.0), stableUnit<Ray<T>, T>(rng));
        const Segment<T> s{arnsf_test::randomVector<T>(rng, 10.0), arnsf_test::randomVector<T>(rng, 10.0)};
        // A line in the plane, a line parallel to it and a zero-length segment.
        const Vector3<T> onPlane = closestPoint(p, arnsf_test::randomVector<T>(rng, 10.0));
        const std::optional<Vector3<T>> across = fixedDirection<Line<T>>(arnsf::math::cross(p.normal(), l.direction()));
        const std::optional<Line<T>> inPlane =
            across ? std::optional<Line<T>>{line(onPlane, *across)} : std::optional<Line<T>>{};
        const Segment<T> point{s.start, s.start};
        inPlaneLines += inPlane ? 1 : 0;
        for (const Motion<T>& motion : halfTurns<T>()) {
            const Plane<T> pA = movedPlane(motion, p, kCompareGeneral);
            const Ray<T> rA = movedRay(motion, r, kCompareGeneral);
            requireMoved(motion, intersect(l, p), intersect(movedLine(motion, l, kCompareGeneral), pA));
            requireMoved(motion, intersect(r, p), intersect(rA, pA));
            requireMoved(motion, intersect(s, p), intersect(movedSegment(motion, s), pA));
            requireMoved(motion, intersect(r, p, loose), intersect(rA, pA, loose));
            requireMoved(motion, intersect(point, p), intersect(movedSegment(motion, point), pA));
            if (inPlane) {
                const Line<T> inPlaneA = movedLine(motion, *inPlane, kCompareGeneral);
                requireMoved(motion, intersect(*inPlane, p), intersect(inPlaneA, pA));
                requireMoved(motion, intersect(*inPlane, p, loose), intersect(inPlaneA, pA, loose));
            }
        }
    }
    REQUIRE(inPlaneLines > 0);
}

TEMPLATE_TEST_CASE("Rigid motion: plane against plane under half-turns", "[geometry][rigid]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(0x7002);
    const IntersectionTolerances<T> loose{T(1e-3), T{0}, T(1e-3)};
    for (int i = 0; i < 100; ++i) {
        const Plane<T> first = plane(stableUnit<Plane<T>, T>(rng), T(rng.uniform(-10.0, 10.0)));
        const Plane<T> second = plane(stableUnit<Plane<T>, T>(rng), T(rng.uniform(-10.0, 10.0)));
        const Plane<T> shifted = plane(first.normal(), first.distance() + T{1});
        for (const Motion<T>& motion : halfTurns<T>()) {
            const Plane<T> firstA = movedPlane(motion, first, kCompareGeneral);
            const Plane<T> secondA = movedPlane(motion, second, kCompareGeneral);
            requireMovedPlanes(motion, intersect(first, second), intersect(firstA, secondA));
            requireMovedPlanes(motion, intersect(first, second, loose), intersect(firstA, secondA, loose));
            // Parallel and coincident pairs, with either orientation.
            requireMovedPlanes(motion, intersect(first, shifted),
                               intersect(firstA, movedPlane(motion, shifted, kCompareGeneral)));
            requireMovedPlanes(motion, intersect(first, flipped(first)),
                               intersect(firstA, movedPlane(motion, flipped(first), kCompareGeneral)));
            requireMovedPlanes(motion, intersect(first, first), intersect(firstA, firstA));
        }
    }
}

TEMPLATE_TEST_CASE("Rigid motion: axis-aligned plane intersections under half-turns and translations",
                   "[geometry][rigid]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(0x7003);
    const std::vector<Motion<T>> motions = halfTurnsWithTranslations<T>();
    for (int i = 0; i < 100; ++i) {
        const Vector3<T> n = axis<T>(rng);
        const Plane<T> p = plane(n, gridValue<T>(rng, 1));
        const Line<T> l = line(gridPoint<T>(rng), axis<T>(rng));
        const Ray<T> r = ray(gridPoint<T>(rng), axis<T>(rng));
        // A segment crossing the plane at t = j/8, so that the point is on the grid.
        const Vector3<T> start = gridPoint<T>(rng, 8);
        Vector3<T> end = gridPoint<T>(rng, 8);
        if (along(n, end) == along(n, start)) {
            end = end + n * std::scalbn(T{8}, std::is_same_v<T, float> ? 0 : -20);
        }
        const T fraction = static_cast<T>(rng.uniformInt(9)) / T{8};
        const Vector3<T> crossing = start + (end - start) * fraction;
        const Plane<T> through = plane(n, along(n, crossing));
        const Segment<T> s{start, end};
        const Plane<T> other = plane(axis<T>(rng), gridValue<T>(rng, 1));
        for (const Motion<T>& motion : motions) {
            const Plane<T> pA = movedPlane(motion, p);
            requireMoved(motion, intersect(l, p), intersect(movedLine(motion, l), pA));
            requireMoved(motion, intersect(r, p), intersect(movedRay(motion, r), pA));
            const auto crossed = intersect(s, through);
            const auto* hit = std::get_if<ParametricPoint<T>>(&crossed);
            REQUIRE(hit);
            REQUIRE(hit->t == fraction);
            REQUIRE(hit->point == crossing);
            requireMoved(motion, crossed, intersect(movedSegment(motion, s), movedPlane(motion, through)));
            requireMovedPlanes(motion, intersect(p, other), intersect(pA, movedPlane(motion, other)));
            requireMovedPlanes(motion, intersect(p, flipped(p)), intersect(pA, movedPlane(motion, flipped(p))));
        }
    }
}

TEMPLATE_TEST_CASE("Rigid motion: tryNormal, isDegenerate and tryBarycentric under half-turns", "[geometry][rigid]",
                   float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(0x7004);
    const std::array<T, 3> degeneracies{T{0}, T(1e-3), T(0.5)};
    const auto check = [&](const Motion<T>& motion, const Triangle<T>& t, const Vector3<T>& x) {
        const Triangle<T> tA = movedTriangle(motion, t);
        const Vector3<T> xA = moved(motion, x);
        for (const T degeneracy : degeneracies) {
            REQUIRE(isDegenerate(tA, degeneracy) == isDegenerate(t, degeneracy));
            const std::optional<Vector3<T>> normal = tryNormal(t, degeneracy);
            const std::optional<Vector3<T>> normalA = tryNormal(tA, degeneracy);
            REQUIRE(normal.has_value() == normalA.has_value());
            if (normal) {
                REQUIRE(*normalA == withSigns(motion.sign, *normal));
            }
            const std::optional<Barycentric<T>> weights = tryBarycentric(t, x, degeneracy);
            const std::optional<Barycentric<T>> weightsA = tryBarycentric(tA, xA, degeneracy);
            REQUIRE(weights.has_value() == weightsA.has_value());
            if (weights) {
                REQUIRE(weightsA->u == weights->u);
                REQUIRE(weightsA->v == weights->v);
                REQUIRE(weightsA->w == weights->w);
            }
        }
    };

    // Half-turns: general inputs, including thin and degenerate triangles.
    int degenerate = 0;
    for (int i = 0; i < 100; ++i) {
        const Vector3<T> a = arnsf_test::randomVector<T>(rng, 10.0);
        const Vector3<T> b = arnsf_test::randomVector<T>(rng, 10.0);
        const Vector3<T> c = arnsf_test::randomVector<T>(rng, 10.0);
        const T lambda = T(rng.uniform(-1.0, 2.0));
        const Vector3<T> thin = a + (b - a) * lambda + arnsf_test::randomVector<T>(rng, 1e-4);
        const Vector3<T> x = arnsf_test::randomVector<T>(rng, 10.0);
        for (const Motion<T>& motion : halfTurns<T>()) {
            check(motion, Triangle<T>{a, b, c}, x);
            check(motion, Triangle<T>{a, b, thin}, x);
            check(motion, Triangle<T>{a, b, a}, x);
        }
        degenerate += isDegenerate(Triangle<T>{a, b, thin}, T(1e-3)) ? 1 : 0;
    }
    REQUIRE(degenerate > 0);

    // Half-turns with translations: vertices and points on the dyadic grid.
    for (int i = 0; i < 50; ++i) {
        const Vector3<T> a = gridPoint<T>(rng);
        const Vector3<T> b = gridPoint<T>(rng);
        const Vector3<T> c = gridPoint<T>(rng);
        const Vector3<T> x = gridPoint<T>(rng);
        for (const Motion<T>& motion : halfTurnsWithTranslations<T>()) {
            check(motion, Triangle<T>{a, b, c}, x);
            check(motion, Triangle<T>{a, b, b}, x);
        }
    }
}
