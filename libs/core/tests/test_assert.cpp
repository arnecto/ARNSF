// SPDX-License-Identifier: Apache-2.0
//
// Assertion evaluation rules (TECHNICAL_SPECIFICATION §6.3, M0-AC-12). Assertion
// *failure* (handler + abort) is tested by the termination tests in
// tests/termination, because a failed assertion always aborts the process.

#include <arnsf/core/assert.hpp>

#include <catch2/catch_test_macros.hpp>

namespace {
int g_evaluations = 0;

// Unused when assertions are compiled out (level 0): the condition is not evaluated.
[[maybe_unused]] bool countedTrue() {
    ++g_evaluations;
    return true;
}
}  // namespace

TEST_CASE("ARNSF_ASSERT evaluates its condition only when the level is >= 1", "[assert]") {
    g_evaluations = 0;
    ARNSF_ASSERT(countedTrue());
    // Release builds (level 0) must not evaluate the condition at all.
    REQUIRE(g_evaluations == (ARNSF_ASSERT_LEVEL >= 1 ? 1 : 0));
}

TEST_CASE("ARNSF_ASSERT_EXPENSIVE evaluates its condition only when the level is 2", "[assert]") {
    g_evaluations = 0;
    ARNSF_ASSERT_EXPENSIVE(countedTrue());
    REQUIRE(g_evaluations == (ARNSF_ASSERT_LEVEL >= 2 ? 1 : 0));
}

TEST_CASE("A passing assertion does not invoke the handler", "[assert]") {
    static bool handlerCalled = false;
    arnsf::core::setAssertionHandler([](const arnsf::core::AssertionInfo&) noexcept { handlerCalled = true; });
    ARNSF_ASSERT(1 + 1 == 2);
    ARNSF_ASSERT_EXPENSIVE(2 * 2 == 4);
    arnsf::core::setAssertionHandler(nullptr);
    REQUIRE_FALSE(handlerCalled);
}
