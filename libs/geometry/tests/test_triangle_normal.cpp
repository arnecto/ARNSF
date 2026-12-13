// SPDX-License-Identifier: Apache-2.0
//
// Procedure DEG and tryNormal (TECHNICAL_SPECIFICATION §8.5.6.6; tests S-zero, S-sub and
// DEG-scale of §8.5.7). Also part of the contraction build (test FP2).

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

static_assert(!noexcept(isDegenerate(Triangled{})));
static_assert(!noexcept(tryNormal(Triangled{})));

namespace {

/// Square-root precision of the exact checks, far below the bounds they verify.
constexpr int kBits = 200;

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

/// Exact `C = (b − a) × (c − a)` and `L² = max ‖eᵢ‖²`.
struct ExactShape {
    ExactVector cross;
    Rational crossSquared;
    Rational longestSquared;
};

template <class T>
ExactShape exactShape(const Triangle<T>& t) {
    const ExactVector a = exactVector(t.a);
    const ExactVector b = exactVector(t.b);
    const ExactVector c = exactVector(t.c);
    const ExactVector e1 = difference(b, a);
    const ExactVector e2 = difference(c, a);
    const ExactVector e3 = difference(c, b);
    Rational longest = dotExact(e1, e1);
    for (const Rational& squared : {dotExact(e2, e2), dotExact(e3, e3)}) {
        if (squared > longest) {
            longest = squared;
        }
    }
    const ExactVector cross = crossExact(e1, e2);
    return {cross, dotExact(cross, cross), longest};
}

/// Guarantees G1 and G2 of §8.5.6.6 with `ρ = ‖C‖/L²`, and Lemma U for well-shaped triangles.
template <class T>
void checkAgainstOracle(const Triangle<T>& t, T degeneracy) {
    const ExactShape shape = exactShape(t);
    const Rational u = exact(std::numeric_limits<T>::epsilon()).timesPow2(-1);
    const Rational limit = exact(degeneracy) * (Rational{1} - Rational{12} * u);
    const Rational limitSquared = limit * limit * shape.longestSquared * shape.longestSquared;

    const bool degenerate = isDegenerate(t, degeneracy);
    const std::optional<Vector3<T>> normal = tryNormal(t, degeneracy);
    REQUIRE(degenerate == !normal.has_value());
    if (shape.crossSquared <= limitSquared) {
        REQUIRE(degenerate);  // G1
    }
    if (degenerate) {
        return;
    }
    REQUIRE(shape.crossSquared > limitSquared);  // G2

    const Vector3<T> n = *normal;
    REQUIRE(std::abs(arnsf::math::lengthSquared(n) - T{1}) <= arnsf::math::sqrtEpsilon<T>());

    // The computed normal is on the side of the exact one, for every non-degenerate result.
    const ExactVector computed = exactVector(n);
    const Rational along = dotExact(computed, shape.cross);
    REQUIRE(along.sign() > 0);

    // Lemma U, checked only for shape ratio >= 2^-10, where the computed L² and N̂ that define the
    // bound agree with the exact ones to far better than the margin used here.
    if (shape.crossSquared.timesPow2(20) < shape.longestSquared * shape.longestSquared) {
        return;
    }
    const Rational crossHigh = arnsf_test::sqrtUpperBound(shape.crossSquared, kBits);
    const Rational epsilon = exact(std::numeric_limits<T>::epsilon());
    const Rational bound = Rational{6} * epsilon * shape.longestSquared / crossHigh + Rational{2} * epsilon;
    // ‖n̂ − ν‖² = ‖n̂‖² − 2 n̂·C/‖C‖ + 1, bounded from above with the upper bound of ‖C‖.
    const Rational errorSquared = dotExact(computed, computed) - Rational{2} * along / crossHigh + Rational{1};
    REQUIRE(errorSquared <= bound * bound);
}

/// `tryNormal` of a triangle without overflow or underflow, with every operation rounded
/// separately (§8.5.6.6 steps 1 to 3; no scaling, which is exact here by S4).
template <class T>
Vector3<T> unfusedNormal(const Triangle<T>& t) {
    const Vector3<T> p = t.b - t.a;
    const Vector3<T> q = t.c - t.a;
    const volatile T x1 = p.y * q.z;
    const volatile T x2 = p.z * q.y;
    const volatile T y1 = p.z * q.x;
    const volatile T y2 = p.x * q.z;
    const volatile T z1 = p.x * q.y;
    const volatile T z2 = p.y * q.x;
    const volatile T x = x1 - x2;
    const volatile T y = y1 - y2;
    const volatile T z = z1 - z2;
    const volatile T xx = x * x;
    const volatile T yy = y * y;
    const volatile T zz = z * z;
    const volatile T xy = xx + yy;
    const volatile T sum = xy + zz;
    const T norm = std::sqrt(sum);
    return {x / norm, y / norm, z / norm};
}

/// The number of random triangles whose `tryNormal` differs from `unfusedNormal`.
template <class T>
int countDifferentNormals() {
    arnsf_test::DeterministicRng rng(0x3008);
    int different = 0;
    for (int i = 0; i < 200; ++i) {
        const Triangle<T> t{arnsf_test::randomVector<T>(rng, 4.0), arnsf_test::randomVector<T>(rng, 4.0),
                            arnsf_test::randomVector<T>(rng, 4.0)};
        const std::optional<Vector3<T>> normal = tryNormal(t);
        REQUIRE(normal);
        different += *normal != unfusedNormal(t) ? 1 : 0;
    }
    return different;
}

template <class T>
Triangle<T> scaledTriangle(const Triangle<T>& t, int exponent) {
    const T s = std::scalbn(T{1}, exponent);
    return {t.a * s, t.b * s, t.c * s};
}

}  // namespace

TEMPLATE_TEST_CASE("tryNormal: right-hand rule on hand-computed triangles", "[geometry]", float, double) {
    using T = TestType;
    const Triangle<T> unit{{T{0}, T{0}, T{1}}, {T{1}, T{0}, T{1}}, {T{0}, T{1}, T{1}}};
    REQUIRE_FALSE(isDegenerate(unit));
    REQUIRE(tryNormal(unit) == Vector3<T>::unitZ());
    REQUIRE(tryNormal(Triangle<T>{unit.a, unit.c, unit.b}) == -Vector3<T>::unitZ());
}

TEMPLATE_TEST_CASE("DEG: coincident and collinear vertices are degenerate", "[geometry]", float, double) {
    using T = TestType;
    const Vector3<T> p{T{1}, T{2}, T{3}};
    const Vector3<T> q{T{2}, T{4}, T{6}};
    const Vector3<T> r{T{3}, T{6}, T{9}};
    for (const Triangle<T>& t : {Triangle<T>{p, p, p}, Triangle<T>{p, p, q}, Triangle<T>{p, q, q}, Triangle<T>{p, q, p},
                                 Triangle<T>{p, q, r}}) {
        REQUIRE(isDegenerate(t));
        REQUIRE_FALSE(tryNormal(t));
    }
}

TEMPLATE_TEST_CASE("DEG: the degeneracy tolerance is a shape ratio", "[geometry]", float, double) {
    using T = TestType;
    const Triangle<T> thin{{}, {T{1}, T{0}, T{0}}, {T{0}, T(0.001), T{0}}};  // rho is about 0.001
    REQUIRE_FALSE(isDegenerate(thin, T(0.0001)));
    REQUIRE(isDegenerate(thin, T(0.01)));
    REQUIRE(isDegenerate(thin, T{1}));
}

TEMPLATE_TEST_CASE("DEG: tiny and huge finite triangles are classified", "[geometry]", float, double) {
    using T = TestType;
    // S-sub: edges 2^(emin + 1).
    const T tiny = std::scalbn(T{1}, std::numeric_limits<T>::min_exponent);
    const Triangle<T> small{{}, {tiny, T{0}, T{0}}, {T{0}, tiny, T{0}}};
    REQUIRE_FALSE(isDegenerate(small));
    REQUIRE(tryNormal(small) == Vector3<T>::unitZ());

    // The difference b - a overflows; the halved vertices are used.
    const T big = std::numeric_limits<T>::max();
    const Triangle<T> wide{{-big, T{0}, T{0}}, {big, T{0}, T{0}}, {T{0}, big, T{0}}};
    REQUIRE_FALSE(isDegenerate(wide));
    REQUIRE(tryNormal(wide) == Vector3<T>::unitZ());
}

TEMPLATE_TEST_CASE("DEG-scale: powers of two do not change the classification", "[geometry]", float, double) {
    using T = TestType;
    const int down = sizeof(T) == sizeof(float) ? -60 : -664;
    const int up = sizeof(T) == sizeof(float) ? 60 : 498;
    arnsf_test::DeterministicRng rng(0x3001);
    for (int i = 0; i < 100; ++i) {
        const Vector3<T> a = arnsf_test::randomVector<T>(rng, 4.0);
        const Vector3<T> b = arnsf_test::randomVector<T>(rng, 4.0);
        // Every second triangle is nearly collinear.
        const Vector3<T> c = i % 2 == 0 ? arnsf_test::randomVector<T>(rng, 4.0)
                                        : a + (b - a) * T(rng.uniform(-1.0, 2.0)) +
                                              arnsf_test::randomVector<T>(rng, 1.0) * arnsf_test::epsilons(T{8});
        const Triangle<T> t{a, b, c};
        const bool degenerate = isDegenerate(t);
        REQUIRE(isDegenerate(scaledTriangle(t, down)) == degenerate);
        REQUIRE(isDegenerate(scaledTriangle(t, up)) == degenerate);
    }
}

#ifdef ARNSF_TEST_CONTRACTION_EFFECTIVE

// Proof that this build also contracts the triangle procedures (test FP2).
TEMPLATE_TEST_CASE("DEG: the contraction build fuses operations", "[geometry]", float, double) {
    REQUIRE(countDifferentNormals<TestType>() > 0);
}

#else

// S4: scaling does not change a bit of the normal where nothing overflows or underflows.
TEMPLATE_TEST_CASE("tryNormal: the scaled path equals the unscaled operations", "[geometry]", float, double) {
    REQUIRE(countDifferentNormals<TestType>() == 0);
}

#endif

#if ARNSF_ASSERT_LEVEL < 2

// §8.5.6.0: without the expensive assertions a non-finite triangle gives an unspecified result,
// never undefined behaviour. Only a UBSan build at such a level can detect undefined behaviour
// here (ARNSF_SANITIZERS=undefined in a release build); no preset or CI job is one.
TEMPLATE_TEST_CASE("DEG: non-finite input without assertions", "[geometry]", float, double) {
    using T = TestType;
    for (const T bad : {std::numeric_limits<T>::quiet_NaN(), std::numeric_limits<T>::infinity()}) {
        for (int slot = 0; slot < 9; ++slot) {
            Triangle<T> t{{}, {T{1}, T{0}, T{0}}, {T{0}, T{1}, T{0}}};
            Vector3<T>& v = slot < 3 ? t.a : slot < 6 ? t.b : t.c;
            (slot % 3 == 0 ? v.x : slot % 3 == 1 ? v.y : v.z) = bad;
            CHECK(isDegenerate(t) == !tryNormal(t).has_value());
        }
    }
}

#endif

TEMPLATE_TEST_CASE("DEG and tryNormal agree with exact arithmetic", "[geometry]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(0x3002);
    for (int i = 0; i < 300; ++i) {
        const Vector3<T> a = arnsf_test::randomVector<T>(rng, 4.0);
        const Vector3<T> b = arnsf_test::randomVector<T>(rng, 4.0);
        Vector3<T> c = arnsf_test::randomVector<T>(rng, 4.0);
        if (i % 3 != 0) {
            const T offset = i % 3 == 1 ? arnsf_test::epsilons(T(rng.uniform(0.0, 64.0))) : T(rng.uniform(0.0, 0.02));
            c = a + (b - a) * T(rng.uniform(-1.0, 2.0)) + arnsf_test::randomVector<T>(rng, 1.0) * offset;
        }
        for (const T degeneracy : {T{0}, T(0.000001), T(0.01)}) {
            checkAgainstOracle(Triangle<T>{a, b, c}, degeneracy);
        }
    }
}
