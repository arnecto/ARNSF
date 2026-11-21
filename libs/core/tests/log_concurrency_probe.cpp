// SPDX-License-Identifier: Apache-2.0
//
// Logs from several threads through the default stderr sink (M0-AC-14, A-7).
// check_log_lines.cmake verifies that every line is whole.
// Usage: arnsf_log_concurrency_probe <threads> <lines-per-thread>

#include <arnsf/core/log.hpp>

#include <arnsf_test/crash_handling.hpp>

#include <cstdlib>
#include <string_view>
#include <thread>
#include <vector>

int main(int argc, char* argv[]) {
    arnsf_test::suppressCrashDialogs();
    if (argc != 3) {
        return 2;
    }
    const int threads = std::atoi(argv[1]);
    const int lines = std::atoi(argv[2]);
    if (threads <= 0 || threads > 26 || lines <= 0) {
        return 2;
    }

    constexpr std::string_view payload =
        "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX";
    std::vector<std::thread> workers;
    workers.reserve(static_cast<std::size_t>(threads));
    for (int t = 0; t < threads; ++t) {
        workers.emplace_back([t, lines, payload] {
            const char name = static_cast<char>('A' + t);
            for (int i = 0; i < lines; ++i) {
                ARNSF_LOG(arnsf::core::LogLevel::Info, "probe t={} seq={} payload={}", name, i, payload);
            }
        });
    }
    for (auto& worker : workers) {
        worker.join();
    }
    return 0;
}
