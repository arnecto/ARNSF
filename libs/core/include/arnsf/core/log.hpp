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
/// - Floating-point arguments are formatted by ARNSF with `std::to_chars` (some
///   standard libraries allocate when `std::format` formats floating point).
///   Supported specs: `{}` (shortest round trip), `{:.N}`, `{:e}`, `{:f}`, `{:g}`
///   and `{:.Ne}` / `{:.Nf}` / `{:.Ng}`, with `std::format` semantics
///   (precision 6 when a type is given without one). Other spec features (fill,
///   alignment, width, sign) are rejected at compile time for floating point.
/// - The sink, its user pointer and the minimum level are set once at startup and
///   are not synchronized with concurrent logging. Logging may happen concurrently
///   from several threads, so custom sinks must be thread-safe. The default sink
///   writes each message and its newline with a single `std::fwrite` to `stderr`.

#include <arnsf/core/config.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <format>
#include <string_view>
#include <system_error>
#include <type_traits>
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

/// Floating-point log argument, formatted with `std::to_chars` (no allocation).
template <std::floating_point T>
struct LogFloat {
    T value;
};

/// Wraps floating-point arguments in `LogFloat`; forwards everything else unchanged.
template <class A>
[[nodiscard]] constexpr decltype(auto) logArgument(A&& argument) noexcept {
    if constexpr (std::floating_point<std::remove_cvref_t<A>>) {
        return LogFloat<std::remove_cvref_t<A>>{argument};
    } else {
        return std::forward<A>(argument);
    }
}

template <class A>
using LogArgument = decltype(logArgument(std::declval<A>()));

/// Not constexpr: reaching it while checking a format string at compile time makes
/// the format string ill-formed (an unsupported floating-point format spec).
inline void unsupportedLogFloatSpec() noexcept {}

/// Formats into a fixed stack buffer (no heap allocation) and emits the message.
template <class... Args>
void logFormatted(LogLevel level, std::format_string<LogArgument<Args>...> format, Args&&... args) {
    std::array<char, kLogBufferSize> buffer{};
    const auto result = std::format_to_n<char*, LogArgument<Args>...>(
        buffer.data(), static_cast<std::ptrdiff_t>(buffer.size()), format, logArgument(std::forward<Args>(args))...);
    const auto required = static_cast<std::size_t>(result.size);
    std::size_t length = std::min(required, buffer.size());
    if (required > buffer.size()) {
        const std::size_t markerStart = buffer.size() - kLogTruncationMarker.size();
        std::ranges::copy(kLogTruncationMarker, buffer.begin() + static_cast<std::ptrdiff_t>(markerStart));
        length = buffer.size();
    }
    emitLog(level, std::string_view(buffer.data(), length));
}

}  // namespace detail
}  // namespace arnsf::core

// Specializing std::formatter for a program-defined type is explicitly permitted.
// NOLINTBEGIN(bugprone-std-namespace-modification)
namespace std {
/// Allocation-free formatting of floating-point log arguments (see the contract above).
template <std::floating_point T>
struct formatter<arnsf::core::detail::LogFloat<T>, char> {
    int precision = -1;  ///< -1: not given.
    char type = '\0';    ///< '\0', 'e', 'f' or 'g'.

    constexpr format_parse_context::iterator parse(format_parse_context& context) {
        auto it = context.begin();
        const auto end = context.end();
        if (it != end && *it == '.') {
            ++it;
            if (it == end || *it < '0' || *it > '9') {
                arnsf::core::detail::unsupportedLogFloatSpec();
            }
            precision = 0;
            while (it != end && *it >= '0' && *it <= '9') {
                precision = precision * 10 + (*it - '0');
                ++it;
            }
        }
        if (it != end && (*it == 'e' || *it == 'f' || *it == 'g')) {
            type = *it;
            ++it;
        }
        if (it != end && *it != '}') {
            arnsf::core::detail::unsupportedLogFloatSpec();
        }
        return it;
    }

    template <class Context>
    typename Context::iterator format(const arnsf::core::detail::LogFloat<T>& argument, Context& context) const {
        std::array<char, 384> digits{};
        char* const first = digits.data();
        char* const last = digits.data() + digits.size();
        std::to_chars_result result{};
        if (type == '\0' && precision < 0) {
            result = std::to_chars(first, last, argument.value);  // shortest round trip
        } else {
            const std::chars_format style = type == 'e'   ? std::chars_format::scientific
                                            : type == 'f' ? std::chars_format::fixed
                                                          : std::chars_format::general;
            // std::format semantics: a presentation type without precision means 6.
            const int effectivePrecision = precision >= 0 ? precision : 6;
            result = std::to_chars(first, last, argument.value, style, effectivePrecision);
        }
        if (result.ec != std::errc{}) {
            // Too long for the stack buffer (e.g. huge values in fixed notation):
            // fall back to the shortest scientific form, which always fits.
            result = std::to_chars(first, last, argument.value, std::chars_format::scientific);
        }
        return std::ranges::copy(first, result.ptr, context.out()).out;
    }
};
}  // namespace std
// NOLINTEND(bugprone-std-namespace-modification)

/// Logs a `std::format`-style message at `level`. Arguments are not evaluated when
/// the level is disabled.
#define ARNSF_LOG(level, ...)                                          \
    do {                                                               \
        if (::arnsf::core::isLogLevelEnabled(level)) {                 \
            ::arnsf::core::detail::logFormatted((level), __VA_ARGS__); \
        }                                                              \
    } while (false)
