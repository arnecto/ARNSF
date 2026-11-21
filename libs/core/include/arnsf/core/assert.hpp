// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Assertions and the process-wide assertion handler (TECHNICAL_SPECIFICATION §6.3, ADR-011).
///
/// - `ARNSF_ASSERT(cond)` is active when `ARNSF_ASSERT_LEVEL >= 1`.
/// - `ARNSF_ASSERT_EXPENSIVE(cond)` is active when `ARNSF_ASSERT_LEVEL >= 2`.
/// - An inactive assertion never evaluates its condition; the condition is an
///   unevaluated operand of `sizeof`, so it is still type-checked.
/// - A failed active assertion calls the installed handler with the expression,
///   file and line. After the handler returns, the library calls `std::abort()`.

#include <arnsf/core/config.hpp>

#include <cstdint>

namespace arnsf::core {

/// Describes a failed assertion. All strings have static storage duration.
struct AssertionInfo {
    const char* expression;  ///< The asserted condition as written in the source.
    const char* file;        ///< Source file of the assertion.
    std::uint32_t line;      ///< Source line of the assertion.
};

/// Handler invoked for a failed assertion. It must not throw (enforced by the
/// type) and must not call ARNSF functions. Execution never continues after it
/// returns: the library then calls `std::abort()`.
using AssertionHandler = void (*)(const AssertionInfo& info) noexcept;

/// Installs `handler`; `nullptr` restores the default handler, which writes one
/// line `ARNSF assertion failed: <expression> at <file>:<line>` to `stderr`.
/// Call once at startup before any other ARNSF call; not synchronized with
/// concurrently failing assertions.
void setAssertionHandler(AssertionHandler handler) noexcept;

namespace detail {
/// Calls the installed handler, then `std::abort()`. Used by the assertion macros.
[[noreturn]] void assertionFailed(const char* expression, const char* file, std::uint32_t line) noexcept;
}  // namespace detail

}  // namespace arnsf::core

#define ARNSF_DETAIL_ASSERT_ACTIVE(condition) \
    ((condition) ? static_cast<void>(0)       \
                 : ::arnsf::core::detail::assertionFailed(#condition, __FILE__, static_cast<std::uint32_t>(__LINE__)))

#define ARNSF_DETAIL_ASSERT_INACTIVE(condition) static_cast<void>(sizeof(static_cast<bool>(condition)))

#if ARNSF_ASSERT_LEVEL >= 1
/// Cheap precondition/invariant check (level >= 1).
#define ARNSF_ASSERT(condition) ARNSF_DETAIL_ASSERT_ACTIVE(condition)
#else
#define ARNSF_ASSERT(condition) ARNSF_DETAIL_ASSERT_INACTIVE(condition)
#endif

#if ARNSF_ASSERT_LEVEL >= 2
/// Expensive check (level >= 2).
#define ARNSF_ASSERT_EXPENSIVE(condition) ARNSF_DETAIL_ASSERT_ACTIVE(condition)
#else
#define ARNSF_ASSERT_EXPENSIVE(condition) ARNSF_DETAIL_ASSERT_INACTIVE(condition)
#endif
