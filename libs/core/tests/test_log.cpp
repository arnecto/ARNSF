// SPDX-License-Identifier: Apache-2.0
//
// Logging (TECHNICAL_SPECIFICATION §7.1, M0-AC-14). Allocation behaviour is tested
// in alloc/test_core_allocations.cpp; concurrency in log_concurrency_probe.cpp.

#include <arnsf/core/log.hpp>

#include <catch2/catch_test_macros.hpp>

#include <format>
#include <string>
#include <string_view>
#include <vector>

using arnsf::core::LogLevel;

namespace {

struct Captured {
    std::vector<LogLevel> levels;
    std::vector<std::string> messages;
};

void captureSink(LogLevel level, std::string_view message, void* user) noexcept {
    auto* captured = static_cast<Captured*>(user);
    captured->levels.push_back(level);
    captured->messages.emplace_back(message);
}

// Installs the capturing sink for one test and restores the defaults afterwards.
class SinkGuard {
public:
    explicit SinkGuard(Captured& captured, LogLevel level) {
        arnsf::core::setLogSink(&captureSink, &captured);
        arnsf::core::setLogLevel(level);
    }
    SinkGuard(const SinkGuard&) = delete;
    SinkGuard& operator=(const SinkGuard&) = delete;
    ~SinkGuard() {
        arnsf::core::setLogSink(nullptr, nullptr);
        arnsf::core::setLogLevel(LogLevel::Info);
    }
};

int g_evaluations = 0;
int counted(int value) {
    ++g_evaluations;
    return value;
}

}  // namespace

TEST_CASE("Default minimum level is Info", "[log]") {
    REQUIRE(arnsf::core::logLevel() == LogLevel::Info);
    REQUIRE(arnsf::core::isLogLevelEnabled(LogLevel::Info));
    REQUIRE(arnsf::core::isLogLevelEnabled(LogLevel::Error));
    REQUIRE_FALSE(arnsf::core::isLogLevelEnabled(LogLevel::Debug));
}

TEST_CASE("Disabled levels do not evaluate arguments", "[log]") {
    Captured captured;
    const SinkGuard guard(captured, LogLevel::Warn);
    g_evaluations = 0;
    ARNSF_LOG(LogLevel::Info, "value {}", counted(1));
    ARNSF_LOG(LogLevel::Debug, "value {}", counted(2));
    REQUIRE(g_evaluations == 0);
    REQUIRE(captured.messages.empty());
}

TEST_CASE("Enabled messages reach the sink with their level", "[log]") {
    Captured captured;
    const SinkGuard guard(captured, LogLevel::Trace);
    g_evaluations = 0;
    ARNSF_LOG(LogLevel::Warn, "body {} has {} contacts", counted(7), 3);
    ARNSF_LOG(LogLevel::Trace, "plain");
    REQUIRE(g_evaluations == 1);
    REQUIRE(captured.messages.size() == 2);
    REQUIRE(captured.levels[0] == LogLevel::Warn);
    REQUIRE(captured.messages[0] == "body 7 has 3 contacts");
    REQUIRE(captured.levels[1] == LogLevel::Trace);
    REQUIRE(captured.messages[1] == "plain");
}

TEST_CASE("Over-long messages are truncated with the marker", "[log]") {
    Captured captured;
    const SinkGuard guard(captured, LogLevel::Info);
    const std::string longText(arnsf::core::kLogBufferSize + 100, 'a');
    ARNSF_LOG(LogLevel::Info, "{}", longText);
    REQUIRE(captured.messages.size() == 1);
    const std::string& message = captured.messages[0];
    REQUIRE(message.size() == arnsf::core::kLogBufferSize);
    REQUIRE(std::string_view(message).ends_with(arnsf::core::kLogTruncationMarker));
    REQUIRE(message.substr(0, 10) == "aaaaaaaaaa");
}

TEST_CASE("A message of exactly the buffer size is not truncated", "[log]") {
    Captured captured;
    const SinkGuard guard(captured, LogLevel::Info);
    const std::string text(arnsf::core::kLogBufferSize, 'b');
    ARNSF_LOG(LogLevel::Info, "{}", text);
    REQUIRE(captured.messages.size() == 1);
    REQUIRE(captured.messages[0] == text);
}

TEST_CASE("setLogSink(nullptr) restores the default sink", "[log]") {
    Captured captured;
    {
        const SinkGuard guard(captured, LogLevel::Info);
        ARNSF_LOG(LogLevel::Info, "captured");
    }
    ARNSF_LOG(LogLevel::Info, "default sink message from test_log.cpp");  // goes to stderr
    REQUIRE(captured.messages.size() == 1);
}

TEST_CASE("Floating-point arguments match std::format for the supported specs", "[log]") {
    Captured captured;
    const SinkGuard guard(captured, LogLevel::Info);
    ARNSF_LOG(LogLevel::Info, "{} {} {:.3f} {:e} {:.2e} {:g} {:.3} {} {}", 1.5, 0.25f, 2.0, 1234.5, 1234.5, 0.0001,
              3.14159, 1e300, -0.0);
    REQUIRE(captured.messages.size() == 1);
    REQUIRE(captured.messages[0] == "1.5 0.25 2.000 1.234500e+03 1.23e+03 0.0001 3.14 1e+300 -0");
    REQUIRE(captured.messages[0] == std::format("{} {} {:.3f} {:e} {:.2e} {:g} {:.3} {} {}", 1.5, 0.25f, 2.0, 1234.5,
                                                1234.5, 0.0001, 3.14159, 1e300, -0.0));
}

TEST_CASE("Fixed notation that does not fit the stack buffer falls back to shortest scientific", "[log]") {
    Captured captured;
    const SinkGuard guard(captured, LogLevel::Info);
    ARNSF_LOG(LogLevel::Info, "{:.100f}", 1e300);  // 301 integer digits + 100 decimals
    REQUIRE(captured.messages.size() == 1);
    REQUIRE(captured.messages[0] == "1e+300");
}

TEST_CASE("Integer, text and mixed arguments are unaffected by the floating-point wrapper", "[log]") {
    Captured captured;
    const SinkGuard guard(captured, LogLevel::Info);
    const std::string_view name = "body";
    const int count = 3;
    ARNSF_LOG(LogLevel::Info, "{} {} {:>4} {:x} {:.1f}", name, count, 7, 255, 0.25);
    REQUIRE(captured.messages.size() == 1);
    REQUIRE(captured.messages[0] == "body 3    7 ff 0.2");
}
