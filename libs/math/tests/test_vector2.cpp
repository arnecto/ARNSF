// SPDX-License-Identifier: Apache-2.0
//
// Vector2 (TECHNICAL_SPECIFICATION §8.4.2, §8.4.7). Accuracy is UNVERIFIED (ADR-035):
// tolerances below are justified checks, not guarantees.

#include <arnsf/math/vector2.hpp>
#include <arnsf/math/vector3.hpp>

#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace arnsf::math;
using arnsf_test::epsilons;

static_assert(std::is_aggregate_v<Vector2f> && std::is_aggregate_v<Vector2d>);
static_assert(std::is_trivially_copyable_v<Vector2f> && std::is_standard_layout_v<Vector2f>);
static_assert(std::is_trivially_copyable_v<Vector2d> && std::is_standard_layout_v<Vector2d>);
static_assert(sizeof(Vector2f) == 2 * sizeof(float));
static_assert(sizeof(Vector2d) == 2 * sizeof(double));
static_assert(Vector2d{}.x == 0.0 && Vector2d{}.y == 0.0);
static_assert(Vector2d{1.0, 2.0}.y == 2.0);  // aggregate order x, y

namespace {
template <class V>
concept IndexableByBrackets = requires(V v) { v[0]; };
template <class V>
concept ConvertibleToVector3 = requires(V v) { static_cast<Vector3<double>>(v); };
}  // namespace
static_assert(!IndexableByBrackets<Vector2d>);   // no operator[] (§8.4.2)
static_assert(!ConvertibleToVector3<Vector2d>);  // no conversions between sizes (MC-2)
static_assert(!std::is_convertible_v<Vector2d, Vector2f>);

TEMPLATE_TEST_CASE("Vector2: default is zero; unit factories", "[vector2]", float, double) {
    using T = TestType;
    using V = Vector2<T>;
    const V d;
    REQUIRE(d.x == T{0});
    REQUIRE(d.y == T{0});
    REQUIRE(V::zero() == d);
    REQUIRE(V::unitX() == V{T{1}, T{0}});
    REQUIRE(V::unitY() == V{T{0}, T{1}});
}

TEMPLATE_TEST_CASE("Vector2: operators and compound forms are exact on small integers", "[vector2]", float, double) {
    using T = TestType;
    using V = Vector2<T>;
    const V a{T{1}, T{-2}};
    const V b{T{4}, T{6}};
    REQUIRE(a + b == V{T{5}, T{4}});
    REQUIRE(b - a == V{T{3}, T{8}});
    REQUIRE(-a == V{T{-1}, T{2}});
    REQUIRE(a * T{2} == V{T{2}, T{-4}});
    REQUIRE(T{2} * a == V{T{2}, T{-4}});
    REQUIRE(b / T{4} == V{T{1}, T(1.5)});
    V c = a;
    c += b;
    REQUIRE(c == V{T{5}, T{4}});
    c -= a;
    REQUIRE(c == b);
    c *= T{2};
    REQUIRE(c == V{T{8}, T{12}});
    c /= T{4};
    REQUIRE(c == V{T{2}, T{3}});
    // Compound forms return the object itself.
    V e = a;
    REQUIRE(&(e += b) == &e);
    REQUIRE(&(e -= b) == &e);
    REQUIRE(&(e *= T{1}) == &e);
    REQUIRE(&(e /= T{1}) == &e);
    // IEEE division by zero.
    // A run-time zero: a literal zero divisor draws the MSVC warning C4723 (potential divide by 0).
    volatile T zeroDivisor = T{0};
    const V q = a / T(zeroDivisor);
    REQUIRE(q.x == std::numeric_limits<T>::infinity());
    REQUIRE(q.y == -std::numeric_limits<T>::infinity());
    REQUIRE(std::isnan((V::zero() / T(zeroDivisor)).x));
}

TEMPLATE_TEST_CASE("Vector2: operator== is exact IEEE equality", "[vector2]", float, double) {
    using T = TestType;
    using V = Vector2<T>;
    const T nan = std::numeric_limits<T>::quiet_NaN();
    REQUIRE(V{T{-0.0}, T{0}} == V{T{0}, T{-0.0}});  // -0 == +0
    REQUIRE_FALSE(V{nan, T{0}} == V{nan, T{0}});    // NaN is unequal to everything
    const V v{T{1}, nan};
    REQUIRE_FALSE(v == v);
    REQUIRE(v != v);
    REQUIRE_FALSE(V{T{1}, T{2}} == V{T{1}, T{3}});
    REQUIRE_FALSE(V{T{1}, T{2}} == V{T{0}, T{2}});
}

TEMPLATE_TEST_CASE("Vector2: dot, lengthSquared, length are exact for 3-4-5", "[vector2]", float, double) {
    using T = TestType;
    using V = Vector2<T>;
    REQUIRE(dot(V{T{1}, T{2}}, V{T{3}, T{4}}) == T{11});
    REQUIRE(dot(V::unitX(), V::unitY()) == T{0});
    REQUIRE(lengthSquared(V{T{3}, T{4}}) == T{25});
    REQUIRE(length(V{T{3}, T{4}}) == T{5});  // sqrt of an exact perfect square is exact (IEEE)
    REQUIRE(length(V::zero()) == T{0});
}

TEMPLATE_TEST_CASE("Vector2: cross sign, antisymmetry, parallel inputs", "[vector2]", float, double) {
    using T = TestType;
    using V = Vector2<T>;
    // Positive when b is counter-clockwise from a.
    REQUIRE(cross(V::unitX(), V::unitY()) == T{1});
    REQUIRE(cross(V::unitY(), V::unitX()) == T{-1});
    const V a{T{2}, T{1}};
    const V b{T{-1}, T{3}};  // 90+ degrees counter-clockwise from a
    REQUIRE(cross(a, b) == T{7});
    REQUIRE(cross(b, a) == -cross(a, b));  // antisymmetry: exact, same two products negated
    REQUIRE(cross(a, a) == T{0});
    REQUIRE(cross(a, a * T{4}) == T{0});  // parallel, exact integers
    REQUIRE(cross(a, -a) == T{0});
    REQUIRE(cross(V::zero(), a) == T{0});
    // Equals the z component of the 3D cross product by definition.
    REQUIRE(cross(V{T{3}, T{5}}, V{T{7}, T{11}}) == T{3} * T{11} - T{5} * T{7});
}

TEMPLATE_TEST_CASE("Vector2: isFinite and approxEqual see every component", "[vector2]", float, double) {
    using T = TestType;
    using V = Vector2<T>;
    const T nan = std::numeric_limits<T>::quiet_NaN();
    const T inf = std::numeric_limits<T>::infinity();
    REQUIRE(isFinite(V{T{1}, T{2}}));
    REQUIRE_FALSE(isFinite(V{nan, T{0}}));
    REQUIRE_FALSE(isFinite(V{T{0}, inf}));
    REQUIRE_FALSE(isFinite(V{T{0}, -inf}));

    const V a{T{1}, T{2}};
    REQUIRE(approxEqual(a, a, T{0}, T{0}));
    REQUIRE(approxEqual(a, V{T{1} + T(0.25), T{2}}, T(0.5), T{0}));
    // One differing component at each position.
    REQUIRE_FALSE(approxEqual(a, V{T{1.5}, T{2}}, T(0.25), T{0}));
    REQUIRE_FALSE(approxEqual(a, V{T{1}, T{2.5}}, T(0.25), T{0}));
    REQUIRE_FALSE(approxEqual(a, V{nan, T{2}}, T{1}, T{1}));
    REQUIRE_FALSE(approxEqual(a, V{T{1}, nan}, T{1}, T{1}));
    REQUIRE_FALSE(approxEqual(V{T{1}, nan}, a, T{1}, T{1}));
    REQUIRE_FALSE(approxEqual(V{nan, T{2}}, a, T{1}, T{1}));
    // Relative tolerance: |a-b| = 0.5 <= 0.25 * max(|a|,|b|) = 0.625 for x = 2.
    REQUIRE(approxEqual(V{T{2}, T{0}}, V{T{2.5}, T{0}}, T{0}, T(0.25)));
}

TEMPLATE_TEST_CASE("Vector2 tryNormalize: nullopt exactly for zero and non-finite", "[vector2]", float, double) {
    using T = TestType;
    using V = Vector2<T>;
    const T nan = std::numeric_limits<T>::quiet_NaN();
    const T inf = std::numeric_limits<T>::infinity();
    REQUIRE_FALSE(tryNormalize(V::zero()).has_value());
    REQUIRE_FALSE(tryNormalize(V{T{-0.0}, T{-0.0}}).has_value());
    REQUIRE_FALSE(tryNormalize(V{T{-0.0}, T{0}}).has_value());
    REQUIRE_FALSE(tryNormalize(V{nan, T{1}}).has_value());
    REQUIRE_FALSE(tryNormalize(V{T{1}, nan}).has_value());
    REQUIRE_FALSE(tryNormalize(V{inf, T{0}}).has_value());
    REQUIRE_FALSE(tryNormalize(V{T{0}, -inf}).has_value());
    REQUIRE_FALSE(tryNormalize(V{inf, nan}).has_value());
    // The same inputs fail with a minLength as well.
    REQUIRE_FALSE(tryNormalize(V::zero(), T{0}).has_value());
    REQUIRE_FALSE(tryNormalize(V{nan, T{1}}, T{0}).has_value());
    REQUIRE_FALSE(tryNormalize(V{inf, T{0}}, T{0}).has_value());
    // 3-4-5: scaled by 4 gives (0.75, 1), length 1.25 - all exact.
    const auto n = tryNormalize(V{T{3}, T{4}});
    REQUIRE(n.has_value());
    REQUIRE(*n == V{T(0.6), T(0.8)});
    REQUIRE(*tryNormalize(V{T{-0.0}, T{2}}) == V::unitY());
    REQUIRE(*tryNormalize(V{T{-5}, T{0}}) == -V::unitX());
}

TEMPLATE_TEST_CASE("Vector2 tryNormalize: subnormal, tiny and huge finite vectors", "[vector2]", float, double) {
    using T = TestType;
    using V = Vector2<T>;
    // Subnormal: the smallest positive value normalizes to a unit axis (division by itself is exact).
    const T denorm = std::numeric_limits<T>::denorm_min();
    REQUIRE(*tryNormalize(V{denorm, T{0}}) == V::unitX());
    REQUIRE(*tryNormalize(V{T{0}, -denorm}) == -V::unitY());
    const auto sub = tryNormalize(V{denorm, denorm});
    REQUIRE(sub.has_value());
    // 1/sqrt(2): one division and one sqrt on exact inputs, error within a few roundings (4 eps).
    REQUIRE(approxEqual(*sub, V{T(0.70710678118654752440), T(0.70710678118654752440)}, epsilons(T{4}), T{0}));
    // Chosen so that lengthSquared underflows / overflows in the naive computation.
    T tiny{};
    T huge{};
    if constexpr (std::is_same_v<T, float>) {
        tiny = 1e-30f;
        huge = 1e30f;
    } else {
        tiny = 1e-200;
        huge = 1e200;
    }
    REQUIRE(lengthSquared(V{tiny, tiny}) < std::numeric_limits<T>::min());
    REQUIRE_FALSE(isFinite(lengthSquared(V{huge, huge})));
    const V expected{T{3} / T{5}, T{4} / T{5}};
    // A handful of roundings on components of magnitude <= 1: 8 eps absolute.
    const T tol = epsilons(T{8});
    const auto small = tryNormalize(V{T{3} * tiny, T{4} * tiny});
    const auto large = tryNormalize(V{T{3} * huge, T{4} * huge});
    REQUIRE(small.has_value());
    REQUIRE(large.has_value());
    REQUIRE(approxEqual(*small, expected, tol, T{0}));
    REQUIRE(approxEqual(*large, expected, tol, T{0}));
    // Largest finite component does not overflow.
    const T maxT = std::numeric_limits<T>::max();
    const auto big = tryNormalize(V{maxT, maxT});
    REQUIRE(big.has_value());
    REQUIRE(approxEqual(*big, V{T(0.70710678118654752440), T(0.70710678118654752440)}, tol, T{0}));
}

TEMPLATE_TEST_CASE("Vector2 tryNormalize with minLength: below, equal, above", "[vector2]", float, double) {
    using T = TestType;
    using V = Vector2<T>;
    const V v{T{3}, T{4}};                               // length exactly 5 (see the exact 3-4-5 case above)
    REQUIRE_FALSE(tryNormalize(v, T{5.5}).has_value());  // length below minLength
    REQUIRE(tryNormalize(v, T{5}).has_value());          // equal: succeeds
    REQUIRE(tryNormalize(v, T{4.5}).has_value());        // above
    REQUIRE(*tryNormalize(v, T{5}) == V{T(0.6), T(0.8)});
    // minLength <= 0 or NaN adds no restriction.
    REQUIRE(tryNormalize(v, T{0}).has_value());
    REQUIRE(tryNormalize(v, T{-1}).has_value());
    REQUIRE(tryNormalize(v, -std::numeric_limits<T>::infinity()).has_value());
    REQUIRE(tryNormalize(v, std::numeric_limits<T>::quiet_NaN()).has_value());
    // Absolute threshold in the units of v (tiny input vs. a large minLength).
    const V shortVector{T(1e-6), T{0}};
    REQUIRE_FALSE(tryNormalize(shortVector, T(1e-3)).has_value());
    REQUIRE(*tryNormalize(shortVector, T(1e-9)) == V::unitX());
    // Infinite minLength rejects every finite vector.
    REQUIRE_FALSE(tryNormalize(v, std::numeric_limits<T>::infinity()).has_value());
}

TEMPLATE_TEST_CASE("Vector2 normalize and tryNormalize give unit vectors (property)", "[vector2]", float, double) {
    using T = TestType;
    using V = Vector2<T>;
    arnsf_test::DeterministicRng rng(202U);
    for (int i = 0; i < 1000; ++i) {
        const V v{static_cast<T>(rng.uniform(-100.0, 100.0)), static_cast<T>(rng.uniform(-100.0, 100.0))};
        if (v == V::zero()) {
            continue;
        }
        const auto n = tryNormalize(v);
        REQUIRE(n.has_value());
        // Unit length up to a few roundings: |len^2 - 1| <= 8 eps.
        REQUIRE(approxEqual(lengthSquared(*n), T{1}, epsilons(T{8}), T{0}));
        // normalize and tryNormalize run the same expressions, so this is a path-consistency check (4 eps).
        REQUIRE(approxEqual(normalize(v), *n, epsilons(T{4}), T{0}));
        // Same direction: |cross(n, v)| is a few roundings of |v|.
        REQUIRE(approxEqual(cross(*n, v), T{0}, epsilons(T{16}) * length(v), T{0}));
    }
}
