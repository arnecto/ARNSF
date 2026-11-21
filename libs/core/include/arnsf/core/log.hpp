// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Logging through a minimal sink interface (TECHNICAL_SPECIFICATION §7.1, ADR-012).
///
/// Contract:
/// - `ARNSF_LOG(level, format, args...)` does not evaluate its arguments when
///   `level` is below the minimum level.
/// - Messages are formatted with `std::format_to_n` into a fixed stack buffer of
///   `kLogBufferSize` bytes; longer messages are truncated and end with
///   `kLogTruncationMarker`. The logging path performs no heap allocation.
/// - The sink, its user pointer and the minimum level are set once at startup and
///   are not synchronized with concurrent logging. Logging may happen concurrently
///   from several threads, so custom sinks must be thread-safe. The default sink
///   writes each message and its newline with a single `std::fwrite` to `stderr`.

#include <arnsf/core/config.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <string_view>
#include <utility>

namespace arnsf::core {

/// Message severity, ordered from least to most severe.
enum class LogLevel : std::uint8_t {
    Trace,
    Debug,
    Info,
    Warn,
    Error,
};

/// Receives one formatted message (without a trailing newline). Must be thread-safe.
using LogSink = void (*)(LogLevel level, std::string_view message, void* user) noexcept;

/// Size of the formatting buffer in bytes, including any truncation marker.
inline constexpr std::size_t kLogBufferSize = 512;

/// Appended (within `kLogBufferSize`) to messages that were truncated.
inline constexpr std::string_view kLogTruncationMarker = "...";

/// Installs `sink` with `user` passed back on every call; `nullptr` restores the
/// default `stderr` sink. Call once at startup; not synchronized.
void setLogSink(LogSink sink, void* user) noexcept;

/// Sets the minimum level that is emitted (default: `LogLevel::Info`). Call once
/// at startup; not synchronized.
void setLogLevel(LogLevel minimumLevel) noexcept;

/// Returns the current minimum level.
[[nodiscard]] LogLevel logLevel() noexcept;

/// True when messages of `level` are emitted.
[[nodiscard]] bool isLogLevelEnabled(LogLevel level) noexcept;

namespace detail {

/// Delivers an already formatted message to the installed sink.
void emitLog(LogLevel level, std::string_view message) noexcept;

/// Formats into a fixed stack buffer (no heap allocation) and emits the message.
template <class... Args>
void logFormatted(LogLevel level, std::format_string<Args...> format, Args&&... args) {
    std::array<char, kLogBufferSize> buffer{};
    const auto result = std::format_to_n(buffer.data(), static_cast<std::ptrdiff_t>(buffer.size()), format,
                                         std::forward<Args>(args)...);
    const auto required = static_cast<std::size_t>(result.size);
    std::size_t length = std::min(required, buffer.size());
    if (required > buffer.size()) {
        const std::size_t markerStart = buffer.size() - kLogTruncationMarker.size();
        std::copy(kLogTruncationMarker.begin(), kLogTruncationMarker.end(),
                  buffer.begin() + static_cast<std::ptrdiff_t>(markerStart));
        length = buffer.size();
    }
    emitLog(level, std::string_view(buffer.data(), length));
}

}  // namespace detail
}  // namespace arnsf::core

/// Logs a `std::format`-style message at `level`. Arguments are not evaluated when
/// the level is disabled.
#define ARNSF_LOG(level, ...)                                          \
    do {                                                               \
        if (::arnsf::core::isLogLevelEnabled(level)) {                 \
            ::arnsf::core::detail::logFormatted((level), __VA_ARGS__); \
        }                                                              \
    } while (false)
