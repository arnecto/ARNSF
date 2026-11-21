// SPDX-License-Identifier: Apache-2.0
//
// Deliberately compiled with a different ARNSF_ASSERT_LEVEL than arnsf_core.
// Building this target must FAIL at link time (TECHNICAL_SPECIFICATION §11.3):
// MSVC reports LNK2038 (detect_mismatch); GCC/Clang report an undefined
// reference to the configuration check symbol.

#if !defined(ARNSF_ASSERT_LEVEL)
#error "ARNSF_ASSERT_LEVEL must come from the arnsf::core target"
#endif

#if ARNSF_ASSERT_LEVEL == 0
#define ARNSF_PROBE_MISMATCHED_LEVEL 1
#else
#define ARNSF_PROBE_MISMATCHED_LEVEL 0
#endif
#undef ARNSF_ASSERT_LEVEL
#define ARNSF_ASSERT_LEVEL ARNSF_PROBE_MISMATCHED_LEVEL

#include <arnsf/core/log.hpp>

int main() {
    // Pull an object file of arnsf_core into the link (needed for MSVC detection).
    arnsf::core::setLogLevel(arnsf::core::LogLevel::Info);
    return 0;
}
