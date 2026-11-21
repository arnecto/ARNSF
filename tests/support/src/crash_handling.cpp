// SPDX-License-Identifier: Apache-2.0

#include <arnsf_test/crash_handling.hpp>

#include <csignal>
#include <cstdlib>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <crtdbg.h>
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace arnsf_test {
namespace {

extern "C" void onAbortSignal(int /*signal*/) {
    static constexpr char message[] = "ARNSF-TEST: abort observed\n";
    // Only async-signal-safe calls here.
#if defined(_WIN32)
    [[maybe_unused]] const int written = _write(2, message, static_cast<unsigned int>(sizeof(message) - 1));
#else
    // glibc marks write() warn_unused_result; a cast to void does not silence GCC.
    [[maybe_unused]] const ssize_t written = write(2, message, sizeof(message) - 1);
#endif
    std::_Exit(kAbortObservedExitCode);
}

}  // namespace

void suppressCrashDialogs() noexcept {
#if defined(_WIN32)
    static_cast<void>(_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT));
    static_cast<void>(_CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE));
    static_cast<void>(_CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR));
    static_cast<void>(_CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE));
    static_cast<void>(_CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR));
    static_cast<void>(SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX));
#endif
}

void installAbortObserver() noexcept {
    static_cast<void>(std::signal(SIGABRT, onAbortSignal));
}

}  // namespace arnsf_test
