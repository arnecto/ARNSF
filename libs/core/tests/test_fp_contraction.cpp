// SPDX-License-Identifier: Apache-2.0
//
// FP contraction must be disabled in ARNSF builds (TECHNICAL_SPECIFICATION §10.9,
// M0-AC-07, resolves A-3). Inputs are read through `volatile` so the compiler
// cannot fold the expression at compile time.
//
// a = 1 + 2^-k, b = 1 - 2^-k, c = -1:
//   exact a*b = 1 - 2^-2k, which rounds to 1.0 when 2k > mantissa bits, so the
//   unfused a*b + c is exactly 0, while the fused fma(a, b, c) = -2^-2k != 0.

#include <catch2/catch_test_macros.hpp>

#include <cmath>

TEST_CASE("double: a*b + c is not contracted into an FMA", "[fp]") {
    volatile double va = 1.0 + 0x1.0p-30;
    volatile double vb = 1.0 - 0x1.0p-30;
    volatile double vc = -1.0;
    const double a = va;
    const double b = vb;
    const double c = vc;
    REQUIRE(std::fma(a, b, c) != 0.0);  // sanity: fused and unfused results differ
    const double unfused = a * b + c;
    REQUIRE(unfused == 0.0);
}

TEST_CASE("float: a*b + c is not contracted into an FMA", "[fp]") {
    volatile float va = 1.0f + 0x1.0p-13f;
    volatile float vb = 1.0f - 0x1.0p-13f;
    volatile float vc = -1.0f;
    const float a = va;
    const float b = vb;
    const float c = vc;
    REQUIRE(std::fma(a, b, c) != 0.0f);
    const float unfused = a * b + c;
    REQUIRE(unfused == 0.0f);
}
