// SPDX-License-Identifier: Apache-2.0
//
// Error model (TECHNICAL_SPECIFICATION §6.2, M0-AC-13).

#include <arnsf/core/error.hpp>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <string_view>
#include <type_traits>

using arnsf::core::Error;
using arnsf::core::ErrorCode;
using arnsf::core::kNoContext;
using arnsf::core::Result;

static_assert(std::is_trivially_copyable_v<Error>);
static_assert(std::is_standard_layout_v<Error>);
static_assert(sizeof(void*) != 8 || sizeof(Error) == 16, "Error is 16 bytes on 64-bit targets");
static_assert(std::is_same_v<std::underlying_type_t<ErrorCode>, std::uint16_t>);
static_assert(std::is_same_v<Result<int>, std::expected<int, Error>>);

namespace {
Result<int> parsePositive(int value) {
    if (value <= 0) {
        return std::unexpected(
            Error{ErrorCode::InvalidArgument, 0, static_cast<std::uint32_t>(-value), "value must be positive"});
    }
    return value;
}
}  // namespace

TEST_CASE("ErrorCode provides the generic categories of §6.2", "[error]") {
    REQUIRE(static_cast<int>(ErrorCode::InvalidArgument) == 1);
    REQUIRE(static_cast<int>(ErrorCode::OutOfRange) == 2);
    REQUIRE(static_cast<int>(ErrorCode::StaleHandle) == 3);
    REQUIRE(static_cast<int>(ErrorCode::CapacityExceeded) == 4);
    REQUIRE(static_cast<int>(ErrorCode::NotFinite) == 5);
    REQUIRE(static_cast<int>(ErrorCode::Unsupported) == 6);
}

TEST_CASE("Error defaults: no module detail, no context, non-null message", "[error]") {
    const Error error{ErrorCode::OutOfRange};
    REQUIRE(error.moduleCode == 0);
    REQUIRE(error.context == kNoContext);
    REQUIRE(error.message != nullptr);
}

TEST_CASE("Error equality compares code and moduleCode only", "[error]") {
    const Error a{ErrorCode::StaleHandle, 0x1001, 5, "first"};
    const Error b{ErrorCode::StaleHandle, 0x1001, 9, "second"};
    const Error c{ErrorCode::StaleHandle, 0x1002, 5, "first"};
    const Error d{ErrorCode::OutOfRange, 0x1001, 5, "first"};
    REQUIRE(a == b);
    REQUIRE_FALSE(a == c);
    REQUIRE_FALSE(a == d);
}

TEST_CASE("Result<T> carries a value or an Error", "[error]") {
    const Result<int> ok = parsePositive(3);
    REQUIRE(ok.has_value());
    REQUIRE(*ok == 3);

    const Result<int> failed = parsePositive(-4);
    REQUIRE_FALSE(failed.has_value());
    REQUIRE(failed.error().code == ErrorCode::InvalidArgument);
    REQUIRE(failed.error().context == 4);
    REQUIRE(std::string_view(failed.error().message) == "value must be positive");

    const Result<void> nothing{};
    REQUIRE(nothing.has_value());
}
