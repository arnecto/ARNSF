// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Build-configuration check (TECHNICAL_SPECIFICATION §11.3).
///
/// `ARNSF_ASSERT_LEVEL` (0, 1 or 2) and `ARNSF_ENABLE_PROFILING` (0 or 1) are set
/// only by ARNSF's CMake, as PUBLIC compile definitions of `arnsf::core`.
/// Every public ARNSF header includes this file directly or indirectly.
///
/// Mismatch detection between ARNSF objects and consumer objects:
///  - MSVC: `#pragma detect_mismatch` makes the linker report LNK2038.
///  - GCC/Clang: every translation unit references a link-time check symbol whose
///    name encodes the configuration. `arnsf_core` defines only the symbol for its
///    own configuration, so a translation unit compiled with different values
///    fails to link with an undefined reference to `arnsf_config_check_a<N>_p<M>`.

#include <arnsf/core/platform.hpp>

#if !defined(ARNSF_ASSERT_LEVEL)
#error "ARNSF_ASSERT_LEVEL is not defined: link the arnsf::core CMake target instead of using ARNSF headers directly"
#endif
#if (ARNSF_ASSERT_LEVEL < 0) || (ARNSF_ASSERT_LEVEL > 2)
#error "ARNSF_ASSERT_LEVEL must be 0, 1 or 2"
#endif
#if !defined(ARNSF_ENABLE_PROFILING)
#error \
    "ARNSF_ENABLE_PROFILING is not defined: link the arnsf::core CMake target instead of using ARNSF headers directly"
#endif
#if (ARNSF_ENABLE_PROFILING != 0) && (ARNSF_ENABLE_PROFILING != 1)
#error "ARNSF_ENABLE_PROFILING must be 0 or 1"
#endif

#define ARNSF_DETAIL_STRINGIFY_IMPL(x) #x
#define ARNSF_DETAIL_STRINGIFY(x) ARNSF_DETAIL_STRINGIFY_IMPL(x)
#define ARNSF_DETAIL_CONFIG_SYMBOL_IMPL(a, p) arnsf_config_check_a##a##_p##p
#define ARNSF_DETAIL_CONFIG_SYMBOL(a, p) ARNSF_DETAIL_CONFIG_SYMBOL_IMPL(a, p)
/// Name of the link-time check symbol for the current configuration.
#define ARNSF_DETAIL_CONFIG_CHECK_SYMBOL ARNSF_DETAIL_CONFIG_SYMBOL(ARNSF_ASSERT_LEVEL, ARNSF_ENABLE_PROFILING)

#if defined(_MSC_VER)
#pragma detect_mismatch("arnsf_assert_level", ARNSF_DETAIL_STRINGIFY(ARNSF_ASSERT_LEVEL))
#pragma detect_mismatch("arnsf_profiling", ARNSF_DETAIL_STRINGIFY(ARNSF_ENABLE_PROFILING))
#endif

/// Defined exactly once, in `arnsf_core`, for the configuration it was built with.
extern "C" const int ARNSF_DETAIL_CONFIG_CHECK_SYMBOL;

#if defined(__GNUC__) || defined(__clang__)
namespace arnsf::core::detail {
// Internal linkage, one per translation unit; `used` keeps the reference to the
// check symbol even when optimizing, so a mismatched configuration cannot link.
[[gnu::used]] static const int* const configCheckReference = &ARNSF_DETAIL_CONFIG_CHECK_SYMBOL;
}  // namespace arnsf::core::detail
#endif

namespace arnsf::core::detail {
/// `ARNSF_ASSERT_LEVEL` as compiled into `arnsf_core` (used by configuration tests).
[[nodiscard]] int compiledAssertLevel() noexcept;
/// `ARNSF_ENABLE_PROFILING` as compiled into `arnsf_core` (used by configuration tests).
[[nodiscard]] int compiledProfiling() noexcept;
}  // namespace arnsf::core::detail
