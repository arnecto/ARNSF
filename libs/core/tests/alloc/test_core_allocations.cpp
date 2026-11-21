// SPDX-License-Identifier: Apache-2.0
//
// Allocation-free paths of arnsf::core (TECHNICAL_SPECIFICATION §6.2, §7.1, §4.2;
// M0-AC-13, M0-AC-14). Label: alloc.

#include <arnsf/core/error.hpp>
#include <arnsf/core/handle_table.hpp>
#include <arnsf/core/log.hpp>

#include <arnsf_test/alloc_counter.hpp>

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <cstdint>
#include <string_view>

using arnsf::core::Error;
using arnsf::core::ErrorCode;
using arnsf::core::LogLevel;
using arnsf::core::Result;

namespace {

Result<double> failing(int code) {
    return std::unexpected(Error{ErrorCode::NotFinite, 0, static_cast<std::uint32_t>(code), "not finite"});
}

std::size_t g_messages = 0;
std::size_t g_lastLength = 0;
void countingSink(LogLevel, std::string_view message, void*) noexcept {
    ++g_messages;
    g_lastLength = message.size();
}

struct Tag {};

}  // namespace

TEST_CASE("Creating, copying and returning an Error through Result allocates nothing", "[alloc][error]") {
    const arnsf_test::AllocationScope scope;
    const Result<double> r = failing(3);
    const Result<double> copy = r;
    const Error error = copy.error();
    const Result<void> ok{};
    const auto allocations = scope.allocations();
    REQUIRE(allocations == 0);
    REQUIRE(error.code == ErrorCode::NotFinite);
    REQUIRE(ok.has_value());
}

TEST_CASE("Logging performs no heap allocation", "[alloc][log]") {
    arnsf::core::setLogSink(&countingSink, nullptr);
    arnsf::core::setLogLevel(LogLevel::Info);
    g_messages = 0;
    // One measured scope per message kind, so a failure names the argument type
    // whose formatting allocates.
    std::uint64_t integerAndText = 0;
    std::uint64_t floatingPoint = 0;
    std::uint64_t disabled = 0;
    std::uint64_t truncated = 0;
    {
        const arnsf_test::AllocationScope scope;
        ARNSF_LOG(LogLevel::Info, "int {} text {}", 42, std::string_view("abc"));
        integerAndText = scope.allocations();
    }
    {
        const arnsf_test::AllocationScope scope;
        ARNSF_LOG(LogLevel::Info, "double {} float {}", 1.5, 0.25f);
        floatingPoint = scope.allocations();
    }
    {
        const arnsf_test::AllocationScope scope;
        ARNSF_LOG(LogLevel::Debug, "disabled {}", 1);  // below the minimum level
        disabled = scope.allocations();
    }
    {
        constexpr std::string_view longText =
            "0123456789012345678901234567890123456789012345678901234567890123456789"
            "0123456789012345678901234567890123456789012345678901234567890123456789";
        const arnsf_test::AllocationScope scope;
        ARNSF_LOG(LogLevel::Warn, "{}{}{}{}{}", longText, longText, longText, longText, longText);
        truncated = scope.allocations();
    }
    arnsf::core::setLogSink(nullptr, nullptr);
    CHECK(integerAndText == 0);
    CHECK(floatingPoint == 0);
    CHECK(disabled == 0);
    CHECK(truncated == 0);
    REQUIRE(g_messages == 3);
    REQUIRE(g_lastLength == arnsf::core::kLogBufferSize);  // truncated
}

TEST_CASE("HandleTable release, isValid and reuse allocate nothing", "[alloc][handle]") {
    arnsf::core::HandleTable<Tag> table;
    const auto a = *table.allocate();
    const auto b = *table.allocate();
    // No Catch2 assertions inside the measured region: only the table is measured.
    const arnsf_test::AllocationScope scope;
    const bool releasedA = table.release(a).has_value();
    const bool releasedB = table.release(b).has_value();
    const bool staleA = !table.isValid(a);
    const auto reused = table.allocate();  // from the free list
    const auto allocations = scope.allocations();
    REQUIRE(allocations == 0);
    REQUIRE(releasedA);
    REQUIRE(releasedB);
    REQUIRE(staleA);
    REQUIRE(reused.has_value());
}
