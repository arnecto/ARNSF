// SPDX-License-Identifier: Apache-2.0
//
// Scalar utilities (TECHNICAL_SPECIFICATION §8.4).

#include <arnsf/math/scalar.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <limits>

using namespace arnsf::math;

TEMPLATE_TEST_CASE("approxEqual uses max(absTol, relTol * scale)", "[scalar]", float, double) {
    using T = TestType;
    // The tolerances below are inputs of approxEqual itself, chosen to sit just
    // inside/outside the boundary; they are not numerical-accuracy tolerances.
    REQUIRE(approxEqual(T{1}, T{1}, T{0}, T{0}));
    REQUIRE(approxEqual(T{1000}, T{1001}, T{0}, T(0.001)));
    REQUIRE_FALSE(approxEqual(T{1000}, T{1002}, T{0}, T(0.001)));
    REQUIRE(approxEqual(T{0}, T(0.0001), T(0.001), T{0}));
    const T inf = std::numeric_limits<T>::infinity();
    const T nan = std::numeric_limits<T>::quiet_NaN();
    REQUIRE(approxEqual(inf, inf, T{0}, T{0}));
    REQUIRE_FALSE(approxEqual(nan, nan, T{1}, T{1}));
    REQUIRE_FALSE(approxEqual(T{1}, nan, T{1}, T{1}));
}

TEMPLATE_TEST_CASE("isFinite, square, sqrtEpsilon, defaultMaxCondition", "[scalar]", float, double) {
    using T = TestType;
    REQUIRE(isFinite(T{1}));
    REQUIRE_FALSE(isFinite(std::numeric_limits<T>::infinity()));
    REQUIRE_FALSE(isFinite(std::numeric_limits<T>::quiet_NaN()));
    REQUIRE(square(T{3}) == T{9});
    const T eps = std::numeric_limits<T>::epsilon();
    REQUIRE(sqrtEpsilon<T>() == std::sqrt(eps));
    REQUIRE(defaultMaxCondition<T>() == T{1} / std::sqrt(eps));
}

TEST_CASE("Documented default thresholds have the stated magnitudes", "[scalar]") {
    REQUIRE(defaultMaxCondition<double>() > 6.7e7);
    REQUIRE(defaultMaxCondition<double>() < 6.8e7);
    REQUIRE(defaultMaxCondition<float>() > 2.8e3f);
    REQUIRE(defaultMaxCondition<float>() < 3.0e3f);
}
