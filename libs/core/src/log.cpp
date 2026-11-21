// SPDX-License-Identifier: Apache-2.0

#include <arnsf/core/log.hpp>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdio>
#include <string_view>

namespace arnsf::core {
namespace {

// Process-wide logging state (TECHNICAL_SPECIFICATION §4.1 rule 9, §7.1).
// Atomics make concurrent *reads* from several threads well-defined; setting the
// state remains a startup-only operation.
std::atomic<LogSink> g_sink{nullptr};
std::atomic<void*> g_sinkUser{nullptr};
std::atomic<LogLevel> g_minimumLevel{LogLevel::Info};

constexpr std::string_view levelTag(LogLevel level) noexcept {
    switch (level) {
    case LogLevel::Trace: return "TRACE";
    case LogLevel::Debug: return "DEBUG";
    case LogLevel::Info: return "INFO";
    case LogLevel::Warn: return "WARN";
    case LogLevel::Error: return "ERROR";
    }
    return "?";
}

// Default sink: "ARNSF [LEVEL] message\n" written with exactly one fwrite.
void defaultSink(LogLevel level, std::string_view message, void* /*user*/) noexcept {
    constexpr std::string_view prefixStart = "ARNSF [";
    constexpr std::string_view prefixEnd = "] ";
    std::array<char, kLogBufferSize + 32> line{};
    std::size_t size = 0;
    const auto append = [&](std::string_view text) noexcept {
        for (const char c : text) {
            if (size + 1 < line.size()) {
                line[size++] = c;
            }
        }
    };
    append(prefixStart);
    append(levelTag(level));
    append(prefixEnd);
    append(message);
    line[size++] = '\n';
    std::fwrite(line.data(), 1, size, stderr);
}

}  // namespace

void setLogSink(LogSink sink, void* user) noexcept {
    g_sinkUser.store(user, std::memory_order_relaxed);
    g_sink.store(sink, std::memory_order_release);
}

void setLogLevel(LogLevel minimumLevel) noexcept {
    g_minimumLevel.store(minimumLevel, std::memory_order_relaxed);
}

LogLevel logLevel() noexcept {
    return g_minimumLevel.load(std::memory_order_relaxed);
}

bool isLogLevelEnabled(LogLevel level) noexcept {
    return static_cast<std::uint8_t>(level) >= static_cast<std::uint8_t>(logLevel());
}

namespace detail {

void emitLog(LogLevel level, std::string_view message) noexcept {
    const LogSink sink = g_sink.load(std::memory_order_acquire);
    if (sink != nullptr) {
        sink(level, message, g_sinkUser.load(std::memory_order_relaxed));
    } else {
        defaultSink(level, message, nullptr);
    }
}

}  // namespace detail
}  // namespace arnsf::core
