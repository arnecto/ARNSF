// SPDX-License-Identifier: Apache-2.0
//
// Vector3 (TECHNICAL_SPECIFICATION §8.4; M0-AC-16, M0-AC-17).

#include <arnsf/math/vector3.hpp>

#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <limits>
#include <type_traits>

using namespace arnsf::math;
using arnsf_test::epsilons;

static_assert(std::is_aggregate_v<Vector3f> && std::is_aggregate_v<Vector3d>);
static_assert(std::is_trivially_copyable_v<Vector3f> && std::is_standard_layout_v<Vector3f>);
static_assert(sizeof(Vector3f) == 3 * sizeof(float));
static_assert(sizeof(Vector3d) == 3 * sizeof(double));
static_assert(Vector3d{}.x == 0.0 && Vector3d{}.y == 0.0 && Vector3d{}.z == 0.0);
static_assert(Vector3d{1.0, 2.0, 3.0}.z == 3.0);  // aggregate order x, y, z

TEMPLATE_TEST_CASE("Vector3 arithmetic, dot and cross", "[vector3]", float, double) {
    using V = Vector3<TestType>;
    using T = TestType;
    const V a{T{1}, T{2}, T{3}};
    const V b{T{4}, T{5}, T{6}};
    REQUIRE(a + b == V{T{5}, T{7}, T{9}});
    REQUIRE(b - a == V{T{3}, T{3}, T{3}});
    REQUIRE(-a == V{T{-1}, T{-2}, T{-3}});
    REQUIRE(a * T{2} == V{T{2}, T{4}, T{6}});
    REQUIRE(T{2} * a == a * T{2});
    REQUIRE(b / T{2} == V{T{2}, T(2.5), T{3}});
    REQUIRE(dot(a, b) == T{32});
    REQUIRE(cross(V::unitX(), V::unitY()) == V::unitZ());  // right-handed
    REQUIRE(cross(V::unitY(), V::unitZ()) == V::unitX());
    REQUIRE(cross(a, b) == V{T{-3}, T{6}, T{-3}});
    REQUIRE(lengthSquared(a) == T{14});
    V c = a;
    c += b;
    c -= a;
    c *= T{2};
    c /= T{4};
    REQUIRE(c == V{T{2}, T(2.5), T{3}});
}

TEMPLATE_TEST_CASE("tryNormalize: zero and non-finite inputs fail", "[vector3]", float, double) {
    using V = Vector3<TestType>;
    using T = TestType;
    REQUIRE_FALSE(tryNormalize(V::zero()).has_value());
    REQUIRE_FALSE(tryNormalize(V{std::numeric_limits<T>::quiet_NaN(), T{1}, T{0}}).has_value());
    REQUIRE_FALSE(tryNormalize(V{std::numeric_limits<T>::infinity(), T{0}, T{0}}).has_value());
    REQUIRE_FALSE(tryNormalize(V::zero(), T{0}).has_value());
}

TEMPLATE_TEST_CASE("tryNormalize: tiny and huge finite vectors normalize (scaled computation)", "[vector3]", float,
                   double) {
    using V = Vector3<TestType>;
    using T = TestType;
    // Chosen so that lengthSquared underflows / overflows in the naive computation.
    // Literals are typed per T: converting 1e200 to float would be out of range.
    T tiny{};
    T huge{};
    if constexpr (std::is_same_v<T, float>) {
        tiny = 1e-30f;
        huge = 1e30f;
    } else {
        tiny = 1e-200;
        huge = 1e200;
    }
    REQUIRE(lengthSquared(V{tiny, tiny, tiny}) < std::numeric_limits<T>::min());
    REQUIRE_FALSE(isFinite(lengthSquared(V{huge, huge, huge})));
    const V expected{T{1} / T{3}, T{2} / T{3}, T{2} / T{3}};
    // A handful of roundings on components of magnitude <= 1: 8 eps absolute.
    const T tol = epsilons(T{8});
    const auto small = tryNormalize(V{tiny, T{2} * tiny, T{2} * tiny});
    const auto large = tryNormalize(V{huge, T{2} * huge, T{2} * huge});
    REQUIRE(small.has_value());
    REQUIRE(large.has_value());
    REQUIRE(approxEqual(*small, expected, tol, T{0}));
    REQUIRE(approxEqual(*large, expected, tol, T{0}));
}

TEMPLATE_TEST_CASE("tryNormalize with minLength uses an absolute, caller-chosen threshold", "[vector3]", float,
                   double) {
    using V = Vector3<TestType>;
    using T = TestType;
    const V shortVector{T(1e-6), T{0}, T{0}};
    REQUIRE_FALSE(tryNormalize(shortVector, T(1e-3)).has_value());
    const auto ok = tryNormalize(shortVector, T(1e-9));
    REQUIRE(ok.has_value());
    REQUIRE(*ok == V::unitX());
}

TEMPLATE_TEST_CASE("normalize and tryNormalize give unit vectors (property)", "[vector3]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(101U);
    for (int i = 0; i < 1000; ++i) {
        const auto v = arnsf_test::randomVector<T>(rng, 100.0);
        const auto n = tryNormalize(v);
        REQUIRE(n.has_value());
        // Unit length up to a few roundings: |len^2 - 1| <= 8 eps.
        REQUIRE(approxEqual(lengthSquared(*n), T{1}, epsilons(T{8}), T{0}));
        REQUIRE(approxEqual(normalize(v), *n, epsilons(T{4}), T{0}));
        // Same direction: n is parallel to v.
        REQUIRE(approxEqual(length(cross(*n, v)), T{0}, epsilons(T{16}) * length(v), T{0}));
    }
}
