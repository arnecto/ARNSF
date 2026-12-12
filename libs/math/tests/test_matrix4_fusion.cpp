// SPDX-License-Identifier: Apache-2.0
//
// Fusion probe of the contraction-effective test target (TECHNICAL_SPECIFICATION §8.4.7,
// ADR-037 item 9). This target is built with floating-point contraction enabled, an exception,
// for tests only, to the contraction-off rule of §10.9. These tests FAIL if no fusion occurred.
// A passing run shows that the flags of this target made the compiler fuse the one minor s0, as
// evaluated by determinant() at that call. It shows nothing about other expressions, including
// those of the inlined inversion code: the compiler decides that separately in each place.

#include <arnsf/math/matrix4.hpp>

#include "matrix4_fusion_case.hpp"

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <limits>

#if !defined(ARNSF_TEST_CONTRACTION_EFFECTIVE)
#error "test_matrix4_fusion.cpp belongs to the contraction-effective test target"
#endif

using namespace arnsf::math;

TEMPLATE_TEST_CASE("Fusion probe: a*b + c is fused in this target", "[matrix4][fusion]", float, double) {
    using T = TestType;
    volatile T va = T{1} + std::numeric_limits<T>::epsilon();
    volatile T vb = T{1} - std::numeric_limits<T>::epsilon();
    volatile T vc = T{-1};
    const T a = va;
    const T b = vb;
    const T c = vc;
    // Unfused: a*b rounds to 1, so the sum is 0. Fused: -eps^2.
    const T r = a * b + c;
    REQUIRE(r != T{0});
}

TEMPLATE_TEST_CASE("Fusion probe: the minors of matrix4.hpp are fused in this target", "[matrix4][fusion]", float,
                   double) {
    using T = TestType;
    const Matrix4<T> m = arnsf_test::fusionMatrix<T>();
    REQUIRE(determinant(m) != T{0});  // exactly 0 without contraction
    // This exactly singular matrix is rejected either way: at step 8 if the minors inside
    // tryInverse are not fused, otherwise by a later test (the condition limit or the guard).
    REQUIRE_FALSE(tryInverse(m).has_value());
    REQUIRE_FALSE(tryInverse(m, std::numeric_limits<T>::max()).has_value());
}
