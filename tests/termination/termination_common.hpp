// SPDX-License-Identifier: Apache-2.0
#pragma once

// Shared setup for assertion termination tests (TECHNICAL_SPECIFICATION §10.4).

#include <arnsf/core/assert.hpp>

#include <arnsf_test/crash_handling.hpp>

#include <cstdio>

namespace arnsf_termination {

/// CTest SKIP_RETURN_CODE: the assertion under test is inactive at this level.
inline constexpr int kSkipped = 77;

/// Prints a unique marker, then returns; the library must then call std::abort().
inline void markerHandler(const arnsf::core::AssertionInfo& info) noexcept {
    std::fprintf(stderr, "ARNSF-TERMINATION-MARKER expression=[%s] line=%u\n", info.expression,
                 static_cast<unsigned>(info.line));
    std::fflush(stderr);
}

/// No dialogs on Windows; abort becomes a plain non-zero exit everywhere.
inline void prepare(bool installMarkerHandler) {
    arnsf_test::suppressCrashDialogs();
    arnsf_test::installAbortObserver();
    if (installMarkerHandler) {
        arnsf::core::setAssertionHandler(&markerHandler);
    }
}

/// Reaching this point means the assertion did not terminate the process.
inline int notTerminated() {
    std::fprintf(stderr, "ARNSF-TERMINATION-FAILURE: execution continued after the assertion\n");
    return 0;  // exit code 0 => the WILL_FAIL test fails
}

}  // namespace arnsf_termination
