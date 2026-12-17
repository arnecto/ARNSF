// SPDX-License-Identifier: Apache-2.0
//
// Plane: construction, point queries, transformed and the scaling procedure
// (TECHNICAL_SPECIFICATION §8.5.4, §8.5.5.6, §8.5.6.4, §8.5.6.5; tests PS-1 to PS-6, SD-1, SD-2,
// K1 to K3, PF-1, S-zero, S-mix and TFP-big of §8.5.7) and flipped(Plane) (§8.5.5.5). Also built
// with FMA contraction (test FP2), where the tests that require bit-identical results (K1, K2,
// PF-1, PS-6) are left out.

#include <arnsf/geometry/plane.hpp>

#include "plane_access.hpp"

#include <arnsf_test/exact.hpp>
#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <utility>

using namespace arnsf::geometry;
using arnsf::math::approxEqual;
using arnsf::math::Transform;
using arnsf::math::Vector3;
using arnsf_test::exact;
using arnsf_test::Rational;

static_assert(noexcept(Planed::tryFromPointNormal({}, {})));
static_assert(noexcept(Planed::tryNormalizingFromPointNormal({}, {})));
static_assert(noexcept(Planed::tryNormalizingFromPointNormal({}, {}, 0.0)));
static_assert(noexcept(Planed::tryFromNormalDistance({}, 0.0)));
static_assert(noexcept(Planed::tryFromPoints({}, {}, {})));
static_assert(!noexcept(Planed::tryFromPoints({}, {}, {}, 0.0)));
static_assert(!noexcept(signedDistance(Planed{}, Vector3<double>{})));
static_assert(!noexcept(distance(Planed{}, Vector3<double>{})));
static_assert(!noexcept(closestPoint(Planed{}, Vector3<double>{})));
static_assert(!noexcept(transformed(Transform<double>{}, Planed{})));
static_assert(noexcept(flipped(Planed{})));

namespace {

constexpr int kBits = 200;

template <class T>
inline constexpr T kInf = std::numeric_limits<T>::infinity();
template <class T>
inline constexpr T kNaN = std::numeric_limits<T>::quiet_NaN();

template <class T>
T powerOfTwo(int exponent) {
    return std::scalbn(T{1}, exponent);
}

/// A plane with a unit normal up to the `isUnit` rule (not exactly unit) and a general offset.
template <class T>
Plane<T> randomPlane(arnsf_test::DeterministicRng& rng, int exponent) {
    const T stretch = T{1} + T(rng.uniform(-0.3, 0.3)) * arnsf::math::sqrtEpsilon<T>();
    const Vector3<T> normal = arnsf_test::randomUnitVector<T>(rng) * stretch;
    const T offset = T(rng.uniform(-10.0, 10.0)) * powerOfTwo<T>(exponent);
    const std::optional<Plane<T>> plane = Plane<T>::tryFromNormalDistance(normal, offset);
    REQUIRE(plane);
    return *plane;
}

/// The bounds of `signedDistance`, `distance` and `closestPoint` (§8.5.6.5) in exact arithmetic.
template <class T>
void checkQueryBounds(const Plane<T>& plane, const Vector3<T>& p) {
    const Rational nx = exact(plane.normal().x);
    const Rational ny = exact(plane.normal().y);
    const Rational nz = exact(plane.normal().z);
    const Rational px = exact(p.x);
    const Rational py = exact(p.y);
    const Rational pz = exact(p.z);
    const Rational d = exact(plane.distance());

    const Rational normSquared = nx * nx + ny * ny + nz * nz;
    const Rational mLow = arnsf_test::sqrtLowerBound(normSquared, kBits);
    const Rational mHigh = arnsf_test::sqrtUpperBound(normSquared, kBits);
    const Rational h = nx * px + ny * py + nz * pz - d;
    const Rational sigma = (nx * px).abs() + (ny * py).abs() + (nz * pz).abs();

    const T largest = std::max({std::abs(p.x), std::abs(p.y), std::abs(p.z), std::abs(plane.distance())});
    REQUIRE(largest > T{0});
    const int e = std::ilogb(largest);
    const int precision = std::numeric_limits<T>::digits;
    const int emin = std::numeric_limits<T>::min_exponent - 1;
    const Rational epsilon = exact(std::numeric_limits<T>::epsilon());
    const Rational eta2e = Rational{1}.timesPow2(emin - precision + 5 + e);
    const Rational tiny = Rational{1}.timesPow2(emin - precision);

    // signedDistance: 6u|h_E| + 1.51 eps Σ/m + eta 2^e + 2^(emin-p), with lower bounds of the terms.
    const Rational bound = Rational{3} * epsilon * h.abs() / mHigh +
                           Rational{151} / Rational{100} * epsilon * sigma / mHigh + eta2e + tiny;
    const T sd = signedDistance(plane, p);
    REQUIRE(std::isfinite(sd));
    const Rational low = h / mLow;
    const Rational high = h / mHigh;
    REQUIRE((exact(sd) - low).abs() <= bound);
    REQUIRE((exact(sd) - high).abs() <= bound);
    const Rational magnitude = exact(distance(plane, p));
    REQUIRE((magnitude - low.abs()).abs() <= bound);
    REQUIRE((magnitude - high.abs()).abs() <= bound);

    // closestPoint: its distance to the plane is at most 7 eps (‖x‖ + |h_E|) + 2 eta 2^e + 2^(emin-p+1).
    const Vector3<T> q = closestPoint(plane, p);
    REQUIRE(arnsf::math::isFinite(q));
    const Rational lengthLow = arnsf_test::sqrtLowerBound(px * px + py * py + pz * pz, kBits);
    const Rational qBound =
        Rational{7} * epsilon * (lengthLow + h.abs() / mHigh) + Rational{2} * eta2e + Rational{2} * tiny;
    const Rational qh = nx * exact(q.x) + ny * exact(q.y) + nz * exact(q.z) - d;
    REQUIRE(qh.abs() / mLow <= qBound);
}

/// `(dot(n, p) − distance) · k̂` with every operation rounded separately.
template <class T>
T unfusedSignedDistance(const Plane<T>& plane, const Vector3<T>& p) {
    const Vector3<T> n = plane.normal();
    const volatile T x = n.x * p.x;
    const volatile T y = n.y * p.y;
    const volatile T z = n.z * p.z;
    const volatile T xy = x + y;
    const volatile T dot = xy + z;
    const volatile T h = dot - plane.distance();
    return h * detail::PlaneAccess::factor(plane);
}

/// `p − (n · k̂) · signedDistance` with every operation rounded separately (the unscaled
/// operation sequence of `closestPoint`).
template <class T>
Vector3<T> unfusedClosestPoint(const Plane<T>& plane, const Vector3<T>& p) {
    const T sd = unfusedSignedDistance(plane, p);
    const Vector3<T> n = plane.normal();
    const T factor = detail::PlaneAccess::factor(plane);
    const volatile T kx = n.x * factor;
    const volatile T ky = n.y * factor;
    const volatile T kz = n.z * factor;
    const volatile T tx = kx * sd;
    const volatile T ty = ky * sd;
    const volatile T tz = kz * sd;
    return {p.x - tx, p.y - ty, p.z - tz};
}

}  // namespace

TEMPLATE_TEST_CASE("Plane: the default is the plane z = 0", "[geometry]", float, double) {
    using T = TestType;
    const Plane<T> plane;
    REQUIRE(plane.normal() == Vector3<T>::unitZ());
    REQUIRE(plane.distance() == T{0});
    REQUIRE(detail::PlaneAccess::factor(plane) == T{1});
    REQUIRE(isValid(plane));
    REQUIRE(signedDistance(plane, Vector3<T>{T{3}, T{4}, T{5}}) == T{5});
}

TEMPLATE_TEST_CASE("Plane: factories validate and normalize only when named so", "[geometry]", float, double) {
    using T = TestType;
    const Vector3<T> point{T{1}, T{2}, T{3}};
    const Vector3<T> unit = Vector3<T>::unitZ();
    const Vector3<T> five{T{0}, T{3}, T{4}};

    const auto fromPoint = Plane<T>::tryFromPointNormal(point, unit);
    REQUIRE(fromPoint);
    REQUIRE(fromPoint->normal() == unit);
    REQUIRE(fromPoint->distance() == T{3});

    REQUIRE_FALSE(Plane<T>::tryFromPointNormal(point, five));
    REQUIRE_FALSE(Plane<T>::tryFromNormalDistance(five, T{0}));
    REQUIRE_FALSE(Plane<T>::tryFromNormalDistance(Vector3<T>::zero(), T{0}));

    const auto normalized = Plane<T>::tryNormalizingFromPointNormal(point, five);
    REQUIRE(normalized);
    REQUIRE(approxEqual(normalized->normal(), Vector3<T>{T{0}, T(0.6), T(0.8)}, arnsf_test::epsilons(T{2}), T{0}));
    REQUIRE(Plane<T>::tryNormalizingFromPointNormal(point, five, T{5}));
    REQUIRE_FALSE(Plane<T>::tryNormalizingFromPointNormal(point, five, T{6}));
    REQUIRE_FALSE(Plane<T>::tryNormalizingFromPointNormal(point, Vector3<T>::zero()));
    REQUIRE_FALSE(Plane<T>::tryNormalizingFromPointNormal(point, Vector3<T>::zero(), T{0}));

    for (const T bad : {kInf<T>, -kInf<T>, kNaN<T>}) {
        const Vector3<T> broken{T{0}, bad, T{0}};
        REQUIRE_FALSE(Plane<T>::tryFromNormalDistance(unit, bad));
        REQUIRE_FALSE(Plane<T>::tryFromNormalDistance(broken, T{0}));
        REQUIRE_FALSE(Plane<T>::tryFromPointNormal(broken, unit));
        REQUIRE_FALSE(Plane<T>::tryFromPointNormal(point, broken));
        REQUIRE_FALSE(Plane<T>::tryNormalizingFromPointNormal(broken, unit));
        REQUIRE_FALSE(Plane<T>::tryNormalizingFromPointNormal(point, broken));
        REQUIRE_FALSE(Plane<T>::tryFromPoints(broken, Vector3<T>::unitX(), Vector3<T>::unitY()));
        REQUIRE_FALSE(Plane<T>::tryFromPoints(Vector3<T>::unitX(), broken, Vector3<T>::unitY()));
        REQUIRE_FALSE(Plane<T>::tryFromPoints(Vector3<T>::unitX(), Vector3<T>::unitY(), broken));
    }

    // A finite point whose offset overflows.
    const T big = std::numeric_limits<T>::max();
    REQUIRE_FALSE(Plane<T>::tryFromPointNormal({big, big, T{0}}, {T(0.6), T(0.8), T{0}}));
}

TEMPLATE_TEST_CASE("Plane: tryFromPoints follows the right-hand rule", "[geometry]", float, double) {
    using T = TestType;
    const Vector3<T> a{T{0}, T{0}, T{1}};
    const Vector3<T> b{T{1}, T{0}, T{1}};
    const Vector3<T> c{T{0}, T{1}, T{1}};
    const auto up = Plane<T>::tryFromPoints(a, b, c);
    REQUIRE(up);
    REQUIRE(up->normal() == Vector3<T>::unitZ());
    REQUIRE(up->distance() == T{1});
    const auto down = Plane<T>::tryFromPoints(a, c, b);
    REQUIRE(down);
    REQUIRE(down->normal() == -Vector3<T>::unitZ());
    REQUIRE(down->distance() == T{-1});

    REQUIRE_FALSE(Plane<T>::tryFromPoints(a, a, c));
    REQUIRE_FALSE(Plane<T>::tryFromPoints(a, b, a + (b - a) * T{2}));
    const Vector3<T> nearly{T{0}, T(0.001), T{1}};
    REQUIRE(Plane<T>::tryFromPoints(a, b, nearly, T(0.0001)));
    REQUIRE_FALSE(Plane<T>::tryFromPoints(a, b, nearly, T(0.01)));
}

// TFP-big: the offset is not representable although the points are not degenerate.
TEMPLATE_TEST_CASE("Plane: tryFromPoints near the largest finite value", "[geometry]", float, double) {
    using T = TestType;
    const T big = std::numeric_limits<T>::max();
    const Vector3<T> a{big * T(0.6), big * T(0.6), big * T(0.6)};
    const T s = big * T(0.1);
    const Triangle<T> t{a, a + Vector3<T>{-s, s, T{0}}, a + Vector3<T>{-s, T{0}, s}};
    REQUIRE_FALSE(isDegenerate(t));
    REQUIRE_FALSE(Plane<T>::tryFromPoints(t.a, t.b, t.c));
}

TEMPLATE_TEST_CASE("Plane: point queries of hand-computed cases", "[geometry]", float, double) {
    using T = TestType;
    const Vector3<T> x = Vector3<T>::unitX();
    const auto through = Plane<T>::tryFromNormalDistance(x, T{0});
    const auto offset = Plane<T>::tryFromNormalDistance(x, T{2});
    REQUIRE(through);
    REQUIRE(offset);

    // PS-1, PS-2, PS-3.
    const Vector3<T> front{T{8}, T{0}, T{0}};
    REQUIRE(signedDistance(*through, front) == T{8});
    REQUIRE(distance(*through, front) == T{8});
    REQUIRE(closestPoint(*through, front) == Vector3<T>::zero());
    REQUIRE(signedDistance(*through, -front) == T{-8});
    REQUIRE(distance(*through, -front) == T{8});
    REQUIRE(closestPoint(*through, -front) == Vector3<T>::zero());
    const Vector3<T> general{T{8}, T{3}, T{-5}};
    REQUIRE(signedDistance(*offset, general) == T{6});
    REQUIRE(closestPoint(*offset, general) == Vector3<T>{T{2}, T{3}, T{-5}});

    // PS-4: large exponents.
    const int large = sizeof(T) == sizeof(float) ? 49 : 599;
    const auto far = Plane<T>::tryFromNormalDistance(x, powerOfTwo<T>(large));
    REQUIRE(far);
    REQUIRE(signedDistance(*far, {powerOfTwo<T>(large + 1), T{0}, T{0}}) == powerOfTwo<T>(large));
    REQUIRE(closestPoint(*far, {powerOfTwo<T>(large + 1), T{0}, T{0}}) == Vector3<T>{powerOfTwo<T>(large), T{0}, T{0}});

    // PS-5: the smallest normal exponent, scaled up.
    const T smallest = powerOfTwo<T>(std::numeric_limits<T>::min_exponent);
    REQUIRE(signedDistance(*through, {smallest, T{0}, T{0}}) == smallest);

    // S-zero: the zero branch.
    REQUIRE(signedDistance(*through, Vector3<T>::zero()) == T{0});
    REQUIRE(closestPoint(*through, Vector3<T>::zero()) == Vector3<T>::zero());
}

// S-mix: one group spans the exponent range.
TEMPLATE_TEST_CASE("Plane: a group of very different magnitudes does not overflow", "[geometry]", float, double) {
    using T = TestType;
    const int emax = std::numeric_limits<T>::max_exponent - 1;
    const int emin = std::numeric_limits<T>::min_exponent - 1;
    const auto plane = Plane<T>::tryFromNormalDistance(Vector3<T>::unitY(), T{0});
    REQUIRE(plane);
    const Vector3<T> p{powerOfTwo<T>(emax - 2), powerOfTwo<T>(emin), T{0}};
    const T sd = signedDistance(*plane, p);
    REQUIRE(std::isfinite(sd));
    // Error at most eta 2^e with e = emax - 2.
    REQUIRE(std::abs(sd - powerOfTwo<T>(emin)) <= powerOfTwo<T>(emin - std::numeric_limits<T>::digits + 5 + emax - 2));
    REQUIRE(arnsf::math::isFinite(closestPoint(*plane, p)));
}

// SD-1 and SD-2: a normal that passes isUnit but is not exactly unit.
TEST_CASE("Plane: the factor corrects a normal that is not exactly unit", "[geometry]") {
    const float c = 1.0F + 0x1p-13F;
    const auto plane = Planef::tryFromNormalDistance({c, 0.0F, 0.0F}, c);  // the plane x = 1
    REQUIRE(plane);
    constexpr float eps = std::numeric_limits<float>::epsilon();

    // §8.5.6.5: 6u |h_E| + 1.51 eps Σ/m, with h_E = 999 and Σ/m = 1000; the other terms are negligible.
    const float bound = 3.0F * eps * 999.0F + 1.51F * eps * 1000.0F;
    REQUIRE(std::abs(signedDistance(*plane, {1000.0F, 0.0F, 0.0F}) - 999.0F) <= bound);

    // The closest point is within 7 eps (‖p‖ + 999) of (1, 5, 5); ‖p‖ is above 1000.
    const Vector3<float> q = closestPoint(*plane, {1000.0F, 5.0F, 5.0F});
    REQUIRE(arnsf::math::length(q - Vector3<float>{1.0F, 5.0F, 5.0F}) <= 7.0F * eps * 1999.0F);
}

TEMPLATE_TEST_CASE("Plane: query bounds hold in exact arithmetic", "[geometry]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(0x3003);
    const int wide = sizeof(T) == sizeof(float) ? 60 : 600;
    // Below the smallest normal number the bounds hold only because the group is scaled (S2).
    const int subnormal = std::numeric_limits<T>::min_exponent - 10;
    for (const int exponent : {subnormal, -wide, -30, 0, 30, wide}) {
        for (int i = 0; i < 40; ++i) {
            const Plane<T> plane = randomPlane<T>(rng, exponent);
            const Vector3<T> p = arnsf_test::randomVector<T>(rng, 10.0) * powerOfTwo<T>(exponent);
            checkQueryBounds(plane, p);
            // A point next to the plane, where the difference cancels.
            checkQueryBounds(plane, closestPoint(plane, p));
        }
    }
}

// K3: the factor travels with copies.
TEMPLATE_TEST_CASE("Plane: copies are equal and answer bit for bit", "[geometry]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(0x3004);
    Plane<T> original = randomPlane<T>(rng, 0);
    const Vector3<T> p = arnsf_test::randomVector<T>(rng, 10.0);
    const T expected = signedDistance(original, p);

    const Plane<T> copy = original;
    Plane<T> assigned;
    assigned = original;
    REQUIRE(copy == original);
    REQUIRE(assigned == original);
    REQUIRE(signedDistance(copy, p) == expected);
    REQUIRE(signedDistance(assigned, p) == expected);
    const Plane<T> moved = std::move(original);
    REQUIRE(moved == copy);
    REQUIRE(signedDistance(moved, p) == expected);
}

// flipped(Plane) (§8.5.5.5): `−normal, −distance`. The factor is computed from the same terms,
// and every query negates or keeps its result exactly, also with contraction (rounding to
// nearest is symmetric).
TEMPLATE_TEST_CASE("Plane: flipped has the opposite orientation", "[geometry]", float, double) {
    using T = TestType;
    const auto check = [](const Plane<T>& plane, const Vector3<T>& p) {
        const Plane<T> reversed = flipped(plane);
        REQUIRE(reversed.normal() == -plane.normal());
        REQUIRE(reversed.distance() == -plane.distance());
        REQUIRE(detail::PlaneAccess::factor(reversed) == detail::PlaneAccess::factor(plane));
        REQUIRE(flipped(reversed) == plane);
        REQUIRE(signedDistance(reversed, p) == -signedDistance(plane, p));
        REQUIRE(distance(reversed, p) == distance(plane, p));
        REQUIRE(closestPoint(reversed, p) == closestPoint(plane, p));
    };

    // The default plane z = 0 and the hand-computed plane of PS-3.
    REQUIRE(flipped(Plane<T>{}).normal() == Vector3<T>{T{0}, T{0}, T{-1}});
    REQUIRE(flipped(Plane<T>{}).distance() == T{0});
    check(Plane<T>{}, Vector3<T>{T{1}, T{2}, T{3}});
    const auto offset = Plane<T>::tryFromNormalDistance(Vector3<T>::unitX(), T{2});
    REQUIRE(offset);
    REQUIRE(signedDistance(flipped(*offset), Vector3<T>{T{8}, T{3}, T{-5}}) == T{-6});
    check(*offset, Vector3<T>{T{8}, T{3}, T{-5}});

    // Normals that are not exactly unit and offsets across the exponent range.
    arnsf_test::DeterministicRng rng(0x3008);
    const int top = sizeof(T) == sizeof(float) ? 100 : 900;
    for (int i = 0; i < 200; ++i) {
        const int exponent = static_cast<int>(rng.uniform(-top, top));
        const Plane<T> plane = randomPlane<T>(rng, exponent);
        check(plane, arnsf_test::randomVector<T>(rng, 10.0) * powerOfTwo<T>(exponent));
    }
}

#ifdef ARNSF_TEST_CONTRACTION_EFFECTIVE

// Proof that this build really contracts the compiled sources (test FP2).
TEMPLATE_TEST_CASE("Plane: the contraction build fuses operations", "[geometry]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(0x3005);
    int different = 0;
    for (int i = 0; i < 200; ++i) {
        const Plane<T> plane = randomPlane<T>(rng, 0);
        const Vector3<T> p = arnsf_test::randomVector<T>(rng, 10.0);
        different += signedDistance(plane, p) != unfusedSignedDistance(plane, p) ? 1 : 0;
    }
    REQUIRE(different > 0);
}

#else

// PS-6 (S4): scaling does not change a bit where nothing overflows or underflows. There is no
// separate fast path, so the scaled procedures are compared with the same operations unscaled, on
// the inputs of PS-1 to PS-3 and on random inputs. This also shows that the production build does
// not contract.
TEMPLATE_TEST_CASE("Plane: the scaled path equals the unscaled operations", "[geometry]", float, double) {
    using T = TestType;
    const auto check = [](const Plane<T>& plane, const Vector3<T>& p) {
        const T expected = unfusedSignedDistance(plane, p);
        REQUIRE(signedDistance(plane, p) == expected);
        REQUIRE(distance(plane, p) == std::abs(expected));
        REQUIRE(closestPoint(plane, p) == unfusedClosestPoint(plane, p));
    };

    // PS-1, PS-2 and PS-3.
    const auto through = Plane<T>::tryFromNormalDistance(Vector3<T>::unitX(), T{0});
    const auto offset = Plane<T>::tryFromNormalDistance(Vector3<T>::unitX(), T{2});
    REQUIRE(through);
    REQUIRE(offset);
    check(*through, Vector3<T>{T{8}, T{0}, T{0}});
    check(*through, Vector3<T>{T{-8}, T{0}, T{0}});
    check(*offset, Vector3<T>{T{8}, T{3}, T{-5}});

    arnsf_test::DeterministicRng rng(0x3005);
    for (int i = 0; i < 200; ++i) {
        check(randomPlane<T>(rng, 0), arnsf_test::randomVector<T>(rng, 10.0));
    }
}

// K1, K2, PF-1: every factory computes the factor from the stored normal.
TEMPLATE_TEST_CASE("Plane: every factory computes the same factor", "[geometry]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(0x3006);
    const auto expectFactor = [](const Plane<T>& plane) {
        const Vector3<T> n = plane.normal();
        REQUIRE(detail::PlaneAccess::factor(plane) == T{1} / std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z));
    };
    expectFactor(Plane<T>{});
    for (int i = 0; i < 100; ++i) {
        const Vector3<T> n = randomPlane<T>(rng, 0).normal();
        const Vector3<T> p = arnsf_test::randomVector<T>(rng, 10.0);
        const auto fromPoint = Plane<T>::tryFromPointNormal(p, n);
        const auto fromDistance = Plane<T>::tryFromNormalDistance(n, arnsf::math::dot(n, p));
        const auto normalizing = Plane<T>::tryNormalizingFromPointNormal(p, n * T{3});
        const auto points = Plane<T>::tryFromPoints(p, p + arnsf_test::randomVector<T>(rng, 1.0),
                                                    p + arnsf_test::randomVector<T>(rng, 1.0));
        REQUIRE(fromPoint);
        REQUIRE(fromDistance);
        REQUIRE(normalizing);
        REQUIRE(points);
        expectFactor(*fromPoint);
        expectFactor(*fromDistance);
        expectFactor(*normalizing);
        expectFactor(*points);
        REQUIRE(*fromPoint == *fromDistance);  // K2
        const auto rebuilt = Plane<T>::tryFromNormalDistance(points->normal(), points->distance());
        REQUIRE(rebuilt);
        REQUIRE(*rebuilt == *points);  // PF-1
    }
}

#endif

TEMPLATE_TEST_CASE("Plane: transformed moves the plane with its points", "[geometry]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(0x3007);
    // An empirical sanity check, not a derived bound: the accuracy of transformed is UNVERIFIED
    // (§8.5.5.6). Magnitudes are at most about 30 (offset 10, points and translation 10·√3); a
    // pessimistic first-order estimate of the error is about as large as this tolerance.
    const T tolerance = arnsf_test::epsilons(T{512});
    for (int i = 0; i < 200; ++i) {
        const Plane<T> plane = randomPlane<T>(rng, 0);
        const Transform<T> t{arnsf_test::randomUnitQuaternion<T>(rng), arnsf_test::randomVector<T>(rng, 10.0)};
        const Vector3<T> p = arnsf_test::randomVector<T>(rng, 10.0);
        const Plane<T> moved = transformed(t, plane);
        REQUIRE(std::abs(signedDistance(moved, t.apply(p)) - signedDistance(plane, p)) <= tolerance);
    }
}
