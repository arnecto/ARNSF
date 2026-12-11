// SPDX-License-Identifier: Apache-2.0
//
// Vector4 (TECHNICAL_SPECIFICATION §8.4.3, §8.4.7). Accuracy is UNVERIFIED (ADR-035):
// tolerances below are justified checks, not guarantees.

#include <arnsf/math/vector3.hpp>
#include <arnsf/math/vector4.hpp>

#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <limits>
#include <type_traits>

using namespace arnsf::math;
using arnsf_test::epsilons;

static_assert(std::is_aggregate_v<Vector4f> && std::is_aggregate_v<Vector4d>);
static_assert(std::is_trivially_copyable_v<Vector4f> && std::is_standard_layout_v<Vector4f>);
static_assert(std::is_trivially_copyable_v<Vector4d> && std::is_standard_layout_v<Vector4d>);
static_assert(sizeof(Vector4f) == 4 * sizeof(float));  // no 16-byte padding
static_assert(sizeof(Vector4d) == 4 * sizeof(double));
static_assert(alignof(Vector4f) == alignof(float) && alignof(Vector4d) == alignof(double));
static_assert(Vector4d{}.x == 0.0 && Vector4d{}.y == 0.0 && Vector4d{}.z == 0.0 && Vector4d{}.w == 0.0);
static_assert(Vector4d{1.0, 2.0, 3.0, 4.0}.w == 4.0);  // aggregate order x, y, z, w

namespace {
template <class V>
concept IndexableByBrackets = requires(V v) { v[0]; };
template <class V>
concept ConvertibleToVector3 = requires(V v) { static_cast<Vector3<double>>(v); };
template <class V>
concept HasCross = requires(V a, V b) { cross(a, b); };
}  // namespace
static_assert(!IndexableByBrackets<Vector4d>);
static_assert(!ConvertibleToVector3<Vector4d>);  // no conversions between sizes (MC-2)
static_assert(!HasCross<Vector4d>);              // no cross product (§8.4.3)

TEMPLATE_TEST_CASE("Vector4: default is zero including w; unit factories", "[vector4]", float, double) {
    using T = TestType;
    using V = Vector4<T>;
    const V d;
    REQUIRE(d.x == T{0});
    REQUIRE(d.y == T{0});
    REQUIRE(d.z == T{0});
    REQUIRE(d.w == T{0});
    REQUIRE(V::zero() == d);
    REQUIRE(V::unitX() == V{T{1}, T{0}, T{0}, T{0}});
    REQUIRE(V::unitY() == V{T{0}, T{1}, T{0}, T{0}});
    REQUIRE(V::unitZ() == V{T{0}, T{0}, T{1}, T{0}});
    REQUIRE(V::unitW() == V{T{0}, T{0}, T{0}, T{1}});
}

TEMPLATE_TEST_CASE("Vector4: operators and compound forms are exact on small integers", "[vector4]", float, double) {
    using T = TestType;
    using V = Vector4<T>;
    const V a{T{1}, T{-2}, T{3}, T{-4}};
    const V b{T{4}, T{6}, T{-8}, T{12}};
    REQUIRE(a + b == V{T{5}, T{4}, T{-5}, T{8}});
    REQUIRE(b - a == V{T{3}, T{8}, T{-11}, T{16}});
    REQUIRE(-a == V{T{-1}, T{2}, T{-3}, T{4}});
    REQUIRE(a * T{2} == V{T{2}, T{-4}, T{6}, T{-8}});
    REQUIRE(T{2} * a == V{T{2}, T{-4}, T{6}, T{-8}});
    REQUIRE(b / T{4} == V{T{1}, T(1.5), T{-2}, T{3}});
    V c = a;
    c += b;
    REQUIRE(c == V{T{5}, T{4}, T{-5}, T{8}});
    c -= a;
    REQUIRE(c == b);
    c *= T{2};
    REQUIRE(c == V{T{8}, T{12}, T{-16}, T{24}});
    c /= T{4};
    REQUIRE(c == V{T{2}, T{3}, T{-4}, T{6}});
    V e = a;
    REQUIRE(&(e += b) == &e);
    REQUIRE(&(e -= b) == &e);
    REQUIRE(&(e *= T{1}) == &e);
    REQUIRE(&(e /= T{1}) == &e);
    // A run-time zero: a literal zero divisor draws the MSVC warning C4723 (potential divide by 0).
    volatile T zeroDivisor = T{0};
    const V q = a / T(zeroDivisor);
    REQUIRE(q.x == std::numeric_limits<T>::infinity());
    REQUIRE(q.y == -std::numeric_limits<T>::infinity());
    REQUIRE(q.w == -std::numeric_limits<T>::infinity());
    REQUIRE(std::isnan((V::zero() / T(zeroDivisor)).w));
}

TEMPLATE_TEST_CASE("Vector4: operator== is exact IEEE equality", "[vector4]", float, double) {
    using T = TestType;
    using V = Vector4<T>;
    const T nan = std::numeric_limits<T>::quiet_NaN();
    REQUIRE(V{T{-0.0}, T{0}, T{-0.0}, T{0}} == V{T{0}, T{-0.0}, T{0}, T{-0.0}});
    REQUIRE_FALSE(V{T{0}, T{0}, T{0}, nan} == V{T{0}, T{0}, T{0}, nan});
    const V v{T{1}, T{2}, nan, T{4}};
    REQUIRE_FALSE(v == v);
    REQUIRE(v != v);
    // One differing component at each position.
    const V base{T{1}, T{2}, T{3}, T{4}};
    REQUIRE_FALSE(base == V{T{0}, T{2}, T{3}, T{4}});
    REQUIRE_FALSE(base == V{T{1}, T{0}, T{3}, T{4}});
    REQUIRE_FALSE(base == V{T{1}, T{2}, T{0}, T{4}});
    REQUIRE_FALSE(base == V{T{1}, T{2}, T{3}, T{0}});
}

TEMPLATE_TEST_CASE("Vector4: dot, lengthSquared, length are exact", "[vector4]", float, double) {
    using T = TestType;
    using V = Vector4<T>;
    REQUIRE(dot(V{T{1}, T{2}, T{3}, T{4}}, V{T{5}, T{6}, T{7}, T{8}}) == T{70});
    REQUIRE(dot(V::unitW(), V::unitW()) == T{1});
    REQUIRE(dot(V::unitX(), V::unitW()) == T{0});
    REQUIRE(lengthSquared(V{T{1}, T{2}, T{2}, T{4}}) == T{25});
    REQUIRE(length(V{T{1}, T{2}, T{2}, T{4}}) == T{5});  // sqrt of an exact perfect square is exact
    REQUIRE(length(V{T{0}, T{0}, T{0}, T{3}}) == T{3});  // w takes part in the Euclidean length
    REQUIRE(length(V::zero()) == T{0});
}

TEMPLATE_TEST_CASE("Vector4: isFinite and approxEqual see every component", "[vector4]", float, double) {
    using T = TestType;
    using V = Vector4<T>;
    const T nan = std::numeric_limits<T>::quiet_NaN();
    const T inf = std::numeric_limits<T>::infinity();
    REQUIRE(isFinite(V{T{1}, T{2}, T{3}, T{4}}));
    REQUIRE_FALSE(isFinite(V{nan, T{0}, T{0}, T{0}}));
    REQUIRE_FALSE(isFinite(V{T{0}, inf, T{0}, T{0}}));
    REQUIRE_FALSE(isFinite(V{T{0}, T{0}, -inf, T{0}}));
    REQUIRE_FALSE(isFinite(V{T{0}, T{0}, T{0}, nan}));

    const V a{T{1}, T{2}, T{3}, T{4}};
    REQUIRE(approxEqual(a, a, T{0}, T{0}));
    REQUIRE(approxEqual(a, V{T{1.25}, T{2.25}, T{3.25}, T{4.25}}, T(0.5), T{0}));
    for (int position = 0; position < 4; ++position) {
        V other = a;
        (position == 0 ? other.x : position == 1 ? other.y : position == 2 ? other.z : other.w) += T{1};
        REQUIRE_FALSE(approxEqual(a, other, T(0.5), T{0}));
        REQUIRE_FALSE(approxEqual(other, a, T(0.5), T{0}));
    }
    REQUIRE_FALSE(approxEqual(a, V{T{1}, T{2}, T{3}, nan}, T{1}, T{1}));
    REQUIRE(approxEqual(V{T{0}, T{0}, T{0}, T{2}}, V{T{0}, T{0}, T{0}, T{2.5}}, T{0}, T(0.25)));
}

TEMPLATE_TEST_CASE("Vector4 tryNormalize: nullopt exactly for zero and non-finite", "[vector4]", float, double) {
    using T = TestType;
    using V = Vector4<T>;
    const T nan = std::numeric_limits<T>::quiet_NaN();
    const T inf = std::numeric_limits<T>::infinity();
    REQUIRE_FALSE(tryNormalize(V::zero()).has_value());
    REQUIRE_FALSE(tryNormalize(V{T{-0.0}, T{-0.0}, T{-0.0}, T{-0.0}}).has_value());
    REQUIRE_FALSE(tryNormalize(V{nan, T{1}, T{0}, T{0}}).has_value());
    REQUIRE_FALSE(tryNormalize(V{T{1}, T{0}, T{0}, nan}).has_value());
    REQUIRE_FALSE(tryNormalize(V{T{0}, inf, T{0}, T{0}}).has_value());
    REQUIRE_FALSE(tryNormalize(V{T{1}, T{2}, nan, T{3}}).has_value());
    REQUIRE_FALSE(tryNormalize(V{T{1}, T{2}, inf, T{3}}).has_value());
    REQUIRE_FALSE(tryNormalize(V{T{1}, T{2}, -inf, T{3}}, T{0}).has_value());
    REQUIRE(*tryNormalize(V{T{-0.0}, T{-0.0}, T{-0.0}, T{3}}) == V::unitW());
    REQUIRE_FALSE(tryNormalize(V{T{0}, T{0}, T{0}, -inf}).has_value());
    REQUIRE_FALSE(tryNormalize(V::zero(), T{0}).has_value());
    REQUIRE_FALSE(tryNormalize(V{T{0}, T{0}, T{0}, nan}, T{0}).has_value());
    REQUIRE_FALSE(tryNormalize(V{inf, T{0}, T{0}, T{0}}, T{0}).has_value());
    // (1,2,2,4)/5 : scaled by 4 gives (0.25, 0.5, 0.5, 1), length sqrt(1.5625) = 1.25, all exact.
    const auto n = tryNormalize(V{T{1}, T{2}, T{2}, T{4}});
    REQUIRE(n.has_value());
    REQUIRE(*n == V{T(0.2), T(0.4), T(0.4), T(0.8)});
    REQUIRE(*tryNormalize(V{T{0}, T{0}, T{0}, T{-7}}) == -V::unitW());  // w is an ordinary component
}

TEMPLATE_TEST_CASE("Vector4 tryNormalize: subnormal, tiny and huge finite vectors", "[vector4]", float, double) {
    using T = TestType;
    using V = Vector4<T>;
    const T denorm = std::numeric_limits<T>::denorm_min();
    REQUIRE(*tryNormalize(V{T{0}, T{0}, denorm, T{0}}) == V::unitZ());
    REQUIRE(*tryNormalize(V{T{0}, T{0}, T{0}, -denorm}) == -V::unitW());
    const auto sub = tryNormalize(V{denorm, denorm, denorm, denorm});
    REQUIRE(sub.has_value());
    // (1,1,1,1)/2: sqrt(4) = 2 exactly, so the result is exact.
    REQUIRE(*sub == V{T(0.5), T(0.5), T(0.5), T(0.5)});
    T tiny{};
    T huge{};
    if constexpr (std::is_same_v<T, float>) {
        tiny = 1e-30f;
        huge = 1e30f;
    } else {
        tiny = 1e-200;
        huge = 1e200;
    }
    REQUIRE(lengthSquared(V{tiny, tiny, tiny, tiny}) < std::numeric_limits<T>::min());
    REQUIRE_FALSE(isFinite(lengthSquared(V{huge, huge, huge, huge})));
    const V expected{T{1} / T{5}, T{2} / T{5}, T{2} / T{5}, T{4} / T{5}};
    // A handful of roundings on components of magnitude <= 1: 8 eps absolute.
    const T tol = epsilons(T{8});
    const auto small = tryNormalize(V{tiny, T{2} * tiny, T{2} * tiny, T{4} * tiny});
    const auto large = tryNormalize(V{huge, T{2} * huge, T{2} * huge, T{4} * huge});
    REQUIRE(small.has_value());
    REQUIRE(large.has_value());
    REQUIRE(approxEqual(*small, expected, tol, T{0}));
    REQUIRE(approxEqual(*large, expected, tol, T{0}));
    const T maxT = std::numeric_limits<T>::max();
    const auto big = tryNormalize(V{maxT, maxT, maxT, maxT});
    REQUIRE(big.has_value());
    REQUIRE(*big == V{T(0.5), T(0.5), T(0.5), T(0.5)});
}

TEMPLATE_TEST_CASE("Vector4 tryNormalize with minLength: below, equal, above", "[vector4]", float, double) {
    using T = TestType;
    using V = Vector4<T>;
    const V v{T{1}, T{2}, T{2}, T{4}};  // length exactly 5
    REQUIRE_FALSE(tryNormalize(v, T{5.5}).has_value());
    REQUIRE(tryNormalize(v, T{5}).has_value());  // equal: succeeds
    REQUIRE(tryNormalize(v, T{4.5}).has_value());
    REQUIRE(tryNormalize(v, T{0}).has_value());
    REQUIRE(tryNormalize(v, T{-1}).has_value());
    REQUIRE(tryNormalize(v, std::numeric_limits<T>::quiet_NaN()).has_value());
    REQUIRE(tryNormalize(v, -std::numeric_limits<T>::infinity()).has_value());
    REQUIRE_FALSE(tryNormalize(v, std::numeric_limits<T>::infinity()).has_value());
    const V shortVector{T{0}, T{0}, T{0}, T(1e-6)};
    REQUIRE_FALSE(tryNormalize(shortVector, T(1e-3)).has_value());
    REQUIRE(*tryNormalize(shortVector, T(1e-9)) == V::unitW());
}

TEMPLATE_TEST_CASE("Vector4 normalize and tryNormalize give unit vectors (property)", "[vector4]", float, double) {
    using T = TestType;
    using V = Vector4<T>;
    arnsf_test::DeterministicRng rng(404U);
    for (int i = 0; i < 1000; ++i) {
        const V v{static_cast<T>(rng.uniform(-100.0, 100.0)), static_cast<T>(rng.uniform(-100.0, 100.0)),
                  static_cast<T>(rng.uniform(-100.0, 100.0)), static_cast<T>(rng.uniform(-100.0, 100.0))};
        if (v == V::zero()) {
            continue;
        }
        const auto n = tryNormalize(v);
        REQUIRE(n.has_value());
        // Unit length up to a few roundings: |len^2 - 1| <= 8 eps.
        REQUIRE(approxEqual(lengthSquared(*n), T{1}, epsilons(T{8}), T{0}));
        // normalize and tryNormalize run the same expressions, so this is a path-consistency check (4 eps).
        REQUIRE(approxEqual(normalize(v), *n, epsilons(T{4}), T{0}));
        // Same direction: n * |v| reproduces v within a few roundings of |v|.
        REQUIRE(approxEqual(*n * length(v), v, epsilons(T{8}) * length(v), T{0}));
    }
}
