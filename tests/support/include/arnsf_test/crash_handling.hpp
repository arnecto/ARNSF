// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Process-level settings for test executables (TECHNICAL_SPECIFICATION §10.4).
/// Never used by libs/: the library does not change process-wide state.

namespace arnsf_test {

/// Exit code used by the abort observer.
inline constexpr int kAbortObservedExitCode = 3;

/// Windows: disables abort, CRT-report and error-reporting dialogs so that a
/// failing or aborting test can never hang a CI job. No-op on other platforms.
void suppressCrashDialogs() noexcept;

/// Installs a SIGABRT handler that writes "ARNSF-TEST: abort observed" to stderr
/// and exits with `kAbortObservedExitCode`. Termination tests use it so that an
/// expected `std::abort()` becomes an ordinary non-zero exit on every platform.
void installAbortObserver() noexcept;

}  // namespace arnsf_test
