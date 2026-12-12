// SPDX-License-Identifier: Apache-2.0
//
// Matrix3 inversion rejections (TECHNICAL_SPECIFICATION §8.4). Also part of the
// contraction-effective test target.

#include <arnsf/math/matrix3.hpp>

#include <arnsf_test/math_helpers.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cmath>
#include <limits>
#include <type_traits>

using namespace arnsf::math;
using arnsf_test::epsilons;

namespace {
// Hides a value from constant folding, so that the run-time arithmetic is tested.
template <class T>
T opaque(T value) {
    volatile T v = value;
    return v;
}

template <class T>
Matrix3<T> uniform(T s) {
    return Matrix3<T>::diagonal({opaque(s), opaque(s), opaque(s)});
}
}  // namespace

TEMPLATE_TEST_CASE("tryInverse rejects a subnormal determinant", "[matrix3]", float, double) {
    using T = TestType;
    using M = Matrix3<T>;
    constexpr bool isFloat = std::is_same_v<T, float>;

    // s*I: without the test the inverse was wrong by up to about 50 percent.
    const std::array<T, 3> scales = isFloat ? std::array<T, 3>{T(1.28e-15), T(2e-15), T(1e-15)}
                                            : std::array<T, 3>{T(1.4e-108), T(2e-108), T(1.95e-108)};
    for (const T s : scales) {
        const M m = uniform(s);
        REQUIRE(std::fpclassify(determinant(m)) == FP_SUBNORMAL);
        REQUIRE_FALSE(tryInverse(m).has_value());
    }

    // Condition number 28 and s^3 about 0.2 of the smallest subnormal: the determinant was
    // computed with the opposite sign, and so was the inverse.
    const T s = opaque(isFloat ? T(6.54e-16) : T(9.96e-109));
    const M wrongSign = M::fromColumns({s, s, s}, {s, T{0}, -s}, {s, T{2} * s, T{2} * s});
    REQUIRE(std::fpclassify(determinant(wrongSign)) == FP_SUBNORMAL);
    REQUIRE_FALSE(tryInverse(wrongSign).has_value());

    // Exactly singular (two equal columns) with a subnormal middle column.
    const T u = std::numeric_limits<T>::denorm_min();
    const Vector3<T> v{opaque(T(1.0625)), opaque(T(1.21875)), opaque(T(1.765625))};
    const M singular = M::fromColumns(v, {opaque(T{-15} * u), opaque(T{-5} * u), opaque(T{39} * u)}, v);
    REQUIRE(std::fpclassify(determinant(singular)) == FP_SUBNORMAL);
    REQUIRE_FALSE(tryInverse(singular).has_value());

    // Either side of the boundary: s^3 just below and just above the smallest normal number.
    REQUIRE_FALSE(tryInverse(uniform(isFloat ? T(2.27e-13) : T(2.81e-103))).has_value());
    const T above = isFloat ? T(2.28e-13) : T(2.82e-103);
    const auto inv = tryInverse(uniform(above));
    REQUIRE(inv.has_value());
    REQUIRE(approxEqual(*inv * uniform(above), M::identity(), epsilons(T{4}), T{0}));
}

TEMPLATE_TEST_CASE("tryInverse rejects a non-finite inverse or condition number", "[matrix3]", float, double) {
    using T = TestType;
    using M = Matrix3<T>;
    constexpr bool isFloat = std::is_same_v<T, float>;
    constexpr T inf = std::numeric_limits<T>::infinity();

    // Finite input and a normal determinant, but the middle row of the inverse is
    // inf - inf = NaN without contraction (infinite with it).
    const T h = opaque(isFloat ? T(1e20) : T(1e200));
    const T d = opaque(isFloat ? T(1e-30) : T(1e-300));
    const M overflow = M::fromColumns({h, h, h}, {d, T{0}, T{0}}, {h, T{2} * h, T{3} * h});
    REQUIRE(std::isnormal(determinant(overflow)));
    REQUIRE_FALSE(tryInverse(overflow).has_value());
    REQUIRE_FALSE(tryInverse(overflow, inf).has_value());

    // 1/c overflows: an infinite element is rejected even without a condition limit.
    const M infinite = M::diagonal({opaque(T{1000}), opaque(T{1000}), opaque(isFloat ? T(2e-39) : T(1e-309))});
    REQUIRE(std::isnormal(determinant(infinite)));
    REQUIRE_FALSE(tryInverse(infinite, inf).has_value());

    // Finite inverse, but the row sum in the norm of m overflows.
    const T big = opaque(isFloat ? T(2e38) : T(1e308));
    const M hugeNorm = M::fromRows({big, big, T{0}}, {T{0}, opaque(T(1e-30)), T{0}}, {T{0}, T{0}, T{1}});
    REQUIRE(std::isnormal(determinant(hugeNorm)));
    REQUIRE_FALSE(tryInverse(hugeNorm, std::numeric_limits<T>::max()).has_value());
}
