// SPDX-License-Identifier: Apache-2.0
//
// Quaternion (TECHNICAL_SPECIFICATION §8.2, §8.4; M0-AC-16, M0-AC-17).

#include <arnsf/math/matrix3.hpp>
#include <arnsf/math/quaternion.hpp>
#include <arnsf/math/vector3.hpp>

#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <numbers>
#include <type_traits>

using namespace arnsf::math;
using arnsf_test::epsilons;

namespace {
// Compile-failure check (M0-AC-16): Quaternion is not an aggregate and has no
// positional 4-scalar constructor, so `Q{a, b, c, d}` must be ill-formed.
template <class Q>
concept BraceConstructibleFrom4 = requires { Q{1.0, 2.0, 3.0, 4.0}; };
template <class Q>
concept BraceConstructibleFrom4f = requires { Q{1.0f, 2.0f, 3.0f, 4.0f}; };
}  // namespace

static_assert(!std::is_aggregate_v<Quaterniond>);
static_assert(!BraceConstructibleFrom4<Quaterniond>);
static_assert(!BraceConstructibleFrom4f<Quaternionf>);
static_assert(std::is_trivially_copyable_v<Quaterniond> && std::is_standard_layout_v<Quaterniond>);
static_assert(sizeof(Quaternionf) == 4 * sizeof(float));
static_assert(sizeof(Quaterniond) == 4 * sizeof(double));

TEMPLATE_TEST_CASE("Quaternion: default is identity; factories set named components", "[quaternion]", float, double) {
    using T = TestType;
    using Q = Quaternion<T>;
    const Q q;
    REQUIRE(q.x == T{0});
    REQUIRE(q.y == T{0});
    REQUIRE(q.z == T{0});
    REQUIRE(q.w == T{1});
    REQUIRE(Q::identity() == q);
    const Q a = Q::fromXYZW(T{1}, T{2}, T{3}, T{4});
    const Q b = Q::fromWXYZ(T{4}, T{1}, T{2}, T{3});
    REQUIRE(a == b);
    REQUIRE(a.x == T{1});
    REQUIRE(a.w == T{4});
}

TEMPLATE_TEST_CASE("Hamilton product: i*j = k, j*k = i, k*i = j, i*i = -1", "[quaternion]", float, double) {
    using T = TestType;
    using Q = Quaternion<T>;
    const Q i = Q::fromXYZW(T{1}, T{0}, T{0}, T{0});
    const Q j = Q::fromXYZW(T{0}, T{1}, T{0}, T{0});
    const Q k = Q::fromXYZW(T{0}, T{0}, T{1}, T{0});
    REQUIRE(i * j == k);
    REQUIRE(j * k == i);
    REQUIRE(k * i == j);
    REQUIRE(i * i == Q::fromXYZW(T{0}, T{0}, T{0}, T{-1}));
    REQUIRE(i * j * k == Q::fromXYZW(T{0}, T{0}, T{0}, T{-1}));  // ijk = -1
}

TEMPLATE_TEST_CASE("Composition: rotate(q_AB * q_BC, v) == rotate(q_AB, rotate(q_BC, v)) (property)", "[quaternion]",
                   float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(401U);
    for (int i = 0; i < 1000; ++i) {
        const auto ab = arnsf_test::randomUnitQuaternion<T>(rng);
        const auto bc = arnsf_test::randomUnitQuaternion<T>(rng);
        const auto v = arnsf_test::randomVector<T>(rng, 10.0);
        // Two rotations of a vector of magnitude <= ~17: 64 eps * 20 absolute.
        REQUIRE(approxEqual(rotate(ab * bc, v), rotate(ab, rotate(bc, v)), epsilons(T{64}) * T{20}, T{0}));
    }
}

TEMPLATE_TEST_CASE("Rotation preserves length (property)", "[quaternion]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(402U);
    for (int i = 0; i < 1000; ++i) {
        const auto q = arnsf_test::randomUnitQuaternion<T>(rng);
        const auto v = arnsf_test::randomVector<T>(rng, 10.0);
        // rotate() is a handful of products and sums per component: relative 32 eps.
        REQUIRE(approxEqual(length(rotate(q, v)), length(v), T{0}, epsilons(T{32})));
    }
}

TEMPLATE_TEST_CASE("Rotation matrix round trip (property)", "[quaternion]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(403U);
    for (int i = 0; i < 1000; ++i) {
        const auto q = arnsf_test::randomUnitQuaternion<T>(rng);
        const auto back = Quaternion<T>::fromRotationMatrix(toRotationMatrix(q));
        // Shepperd's method is stable; angular error is a few eps: 64 eps radians.
        REQUIRE(sameRotation(q, back, epsilons(T{64})));
        const auto v = arnsf_test::randomVector<T>(rng, 10.0);
        REQUIRE(approxEqual(toRotationMatrix(q) * v, rotate(q, v), epsilons(T{64}) * T{20}, T{0}));
    }
}

TEMPLATE_TEST_CASE("Axis-angle near 0 and near pi", "[quaternion]", float, double) {
    using T = TestType;
    using Q = Quaternion<T>;
    const T pi = std::numbers::pi_v<T>;
    const auto axis = normalize(Vector3<T>{T{1}, T{2}, T{-2}});

    // Near 0: angularDistance is accurate (atan2 form), unlike 2*acos(|dot|).
    const T small = std::is_same_v<T, float> ? T(1e-5) : T(1e-10);
    const auto qs = Q::fromAxisAngle(axis, small);
    REQUIRE(approxEqual(angularDistance(Q::identity(), qs), small, T{0}, epsilons(T{64})));

    // Near pi and exactly pi (trace = -1 branch of fromRotationMatrix).
    for (const T angle : {pi - T(1e-3), pi}) {
        const auto q = Q::fromAxisAngle(axis, angle);
        const auto back = Q::fromRotationMatrix(toRotationMatrix(q));
        REQUIRE(sameRotation(q, back, epsilons(T{64})));
        // Relative 64 eps: sin/cos of the half angle plus the atan2 in angularDistance.
        REQUIRE(approxEqual(angularDistance(Q::identity(), q), angle, T{0}, epsilons(T{64})));
    }
    // An angle slightly above pi is the same rotation as the complementary angle
    // about the opposite axis.
    const auto over = Q::fromAxisAngle(axis, pi + T(0.25));
    const auto under = Q::fromAxisAngle(-axis, pi - T(0.25));
    REQUIRE(sameRotation(over, under, epsilons(T{64})));
}

TEMPLATE_TEST_CASE("angularDistance and sameRotation are sign-invariant", "[quaternion]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(404U);
    for (int i = 0; i < 1000; ++i) {
        const auto a = arnsf_test::randomUnitQuaternion<T>(rng);
        const auto b = arnsf_test::randomUnitQuaternion<T>(rng);
        REQUIRE(angularDistance(a, b) == angularDistance(a, -b));
        REQUIRE(angularDistance(a, b) >= T{0});
        REQUIRE(angularDistance(a, b) <= std::numbers::pi_v<T>);
        REQUIRE(sameRotation(a, -a, T{0}));
    }
}

TEMPLATE_TEST_CASE("slerp: endpoints, midpoint and shortest path", "[quaternion]", float, double) {
    using T = TestType;
    using Q = Quaternion<T>;
    arnsf_test::DeterministicRng rng(405U);
    for (int i = 0; i < 500; ++i) {
        const auto a = arnsf_test::randomUnitQuaternion<T>(rng);
        const auto b = arnsf_test::randomUnitQuaternion<T>(rng);
        REQUIRE(slerp(a, b, T{0}) == a);  // exact
        REQUIRE(sameRotation(slerp(a, b, T{1}), b, epsilons(T{64})));
        // Midpoint lies halfway along the shortest arc. Absolute angle tolerance
        // 256 eps: slerp weights (sin of products), a weighted sum and two
        // angularDistance evaluations each contribute a few roundings; angles are <= pi.
        const auto mid = slerp(a, b, T(0.5));
        const T half = angularDistance(a, b) / T{2};
        REQUIRE(approxEqual(angularDistance(a, mid), half, epsilons(T{256}), T{0}));
        REQUIRE(approxEqual(angularDistance(mid, b), half, epsilons(T{256}), T{0}));
        REQUIRE(isUnit(mid));
        // -b represents the same rotation; the result is the same rotation.
        REQUIRE(sameRotation(slerp(a, -b, T(0.3)), slerp(a, b, T(0.3)), epsilons(T{64})));
        REQUIRE(sameRotation(nlerp(a, -b, T(0.3)), nlerp(a, b, T(0.3)), epsilons(T{64})));
    }

    // 270 degrees about +Z is -90 degrees on the shortest path: the midpoint is -45 degrees.
    const T pi = std::numbers::pi_v<T>;
    const auto b = Q::fromAxisAngle(Vector3<T>::unitZ(), T{3} * pi / T{2});
    const auto mid = slerp(Q::identity(), b, T(0.5));
    REQUIRE(sameRotation(mid, Q::fromAxisAngle(Vector3<T>::unitZ(), -pi / T{4}), epsilons(T{64})));
}

TEMPLATE_TEST_CASE("slerp small-angle fallback stays finite and accurate", "[quaternion]", float, double) {
    using T = TestType;
    using Q = Quaternion<T>;
    const T tiny = sqrtEpsilon<T>() / T{16};  // below the fallback threshold
    const auto a = Q::fromAxisAngle(Vector3<T>::unitX(), T(0.5));
    const auto b = a * Q::fromAxisAngle(Vector3<T>::unitY(), tiny);
    const auto mid = slerp(a, b, T(0.5));
    REQUIRE(isFinite(mid));
    REQUIRE(isUnit(mid));
    // 16 eps: nlerp fallback adds a few roundings to angles far below sqrt(eps).
    REQUIRE(angularDistance(a, mid) <= angularDistance(a, b) + epsilons(T{16}));
    REQUIRE(sameRotation(slerp(a, a, T(0.7)), a, epsilons(T{16})));  // identical inputs
}

TEMPLATE_TEST_CASE("isUnit and normalize", "[quaternion]", float, double) {
    using T = TestType;
    using Q = Quaternion<T>;
    REQUIRE(isUnit(Q::identity()));
    const Q q = Q::fromXYZW(T{1}, T{2}, T{3}, T{4});
    REQUIRE_FALSE(isUnit(q));
    const Q n = normalize(q);
    REQUIRE(isUnit(n));
    // 8 eps: one division per component and a 4-term sum of squares.
    REQUIRE(approxEqual(lengthSquared(n), T{1}, epsilons(T{8}), T{0}));
    REQUIRE(conjugate(n) == Q::fromXYZW(-n.x, -n.y, -n.z, n.w));
}
