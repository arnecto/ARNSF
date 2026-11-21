// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Error model (TECHNICAL_SPECIFICATION §6.2, ADR-011).
///
/// `Error` is a trivially copyable, allocation-free value. `code` is a generic
/// category defined here; `moduleCode` carries module-specific detail
/// (high 4 bits = module slot, low 12 bits = module-local code, 0 = none). Each
/// module defines its own error enum with values that include its slot;
/// `arnsf::core` never names those enums.

#include <arnsf/core/config.hpp>

#include <cstdint>
#include <expected>
#include <type_traits>

namespace arnsf::core {

/// Generic error categories shared by all modules.
// The 16-bit width is fixed by TECHNICAL_SPECIFICATION §6.2 (Error layout).
enum class ErrorCode : std::uint16_t {  // NOLINT(performance-enum-size)
    InvalidArgument = 1,                ///< A parameter or descriptor violates a documented constraint.
    OutOfRange,                         ///< An index or value is outside a documented range.
    StaleHandle,                        ///< A handle does not refer to a live object.
    CapacityExceeded,                   ///< A fixed or index capacity is exhausted.
    NotFinite,                          ///< NaN or infinity where a finite value is required.
    Unsupported,                        ///< A valid request the implementation does not support.
};

/// `Error::context` value meaning "no context".
inline constexpr std::uint32_t kNoContext = 0xFFFF'FFFFu;

/// Recoverable error returned through `Result<T>`.
///
/// Construct with an explicit `code`, e.g.
/// `Error{ErrorCode::InvalidArgument, 0, index, "mass must be positive"}`.
/// Limitations: no dynamic text, no cause chain, 32-bit context.
struct Error {
    ErrorCode code;                      ///< Generic category.
    std::uint16_t moduleCode = 0;        ///< Module slot (high 4 bits) + module-local code; 0 = none.
    std::uint32_t context = kNoContext;  ///< E.g. offending element index; `kNoContext` if unused.
    const char* message = "";            ///< Static string (string literal), never null, English.

    /// Errors are equal when `code` and `moduleCode` are equal; `context` and
    /// `message` are diagnostic only.
    [[nodiscard]] friend constexpr bool operator==(const Error& a, const Error& b) noexcept {
        return a.code == b.code && a.moduleCode == b.moduleCode;
    }
};

static_assert(std::is_trivially_copyable_v<Error>);
static_assert(std::is_standard_layout_v<Error>);

/// Result of an operation that can fail recoverably.
/// Library code never calls `value()` on it (it may throw).
template <class T>
using Result = std::expected<T, Error>;

}  // namespace arnsf::core
