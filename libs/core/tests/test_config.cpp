// SPDX-License-Identifier: Apache-2.0
//
// Configuration propagation (TECHNICAL_SPECIFICATION §11.3, M0-AC-08).

#include <arnsf/core/config.hpp>

#include <catch2/catch_test_macros.hpp>

#include <string_view>

TEST_CASE("Consumer translation units see the configuration arnsf_core was built with", "[config]") {
    REQUIRE(arnsf::core::detail::compiledAssertLevel() == ARNSF_ASSERT_LEVEL);
    REQUIRE(arnsf::core::detail::compiledProfiling() == ARNSF_ENABLE_PROFILING);
}

TEST_CASE("Default assertion level follows the build configuration", "[config]") {
    constexpr std::string_view configName = ARNSF_TEST_CONFIG_NAME;
    constexpr std::string_view explicitLevel = ARNSF_TEST_EXPLICIT_ASSERT_LEVEL;
    int expected = 0;
    if (explicitLevel.empty()) {
        // Default: 2 in Debug, 0 in every other configuration (§11.3).
        expected = configName == "Debug" ? 2 : 0;
    } else {
        expected = explicitLevel.front() - '0';
    }
    INFO("configuration: " << configName << ", explicit level: '" << explicitLevel << "'");
    REQUIRE(ARNSF_ASSERT_LEVEL == expected);
}
