// SPDX-License-Identifier: Apache-2.0

#include <arnsf/core/assert.hpp>

#include <array>
#include <atomic>
#include <charconv>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <string_view>

namespace arnsf::core {
namespace {

// Process-wide handler (TECHNICAL_SPECIFICATION §4.1 rule 9). nullptr = default.
std::atomic<AssertionHandler> g_assertionHandler{nullptr};

// Bounded, allocation-free line builder for the default handler.
class LineBuffer {
public:
    void append(std::string_view text) noexcept {
        for (const char c : text) {
            if (m_size + 1 >= m_buffer.size()) {
                return;  // Truncate, keeping room for the final newline.
            }
            m_buffer[m_size++] = c;
        }
    }

    void appendNumber(std::uint32_t value) noexcept {
        std::array<char, 16> digits{};
        const auto result = std::to_chars(digits.data(), digits.data() + digits.size(), value);
        append(std::string_view(digits.data(), static_cast<std::size_t>(result.ptr - digits.data())));
    }

    void writeLine(std::FILE* stream) noexcept {
        m_buffer[m_size++] = '\n';
        std::fwrite(m_buffer.data(), 1, m_size, stream);
        std::fflush(stream);
    }

private:
    std::array<char, 1024> m_buffer{};
    std::size_t m_size = 0;
};

void defaultAssertionHandler(const AssertionInfo& info) noexcept {
    LineBuffer line;
    line.append("ARNSF assertion failed: ");
    line.append(info.expression != nullptr ? info.expression : "?");
    line.append(" at ");
    line.append(info.file != nullptr ? info.file : "?");
    line.append(":");
    line.appendNumber(info.line);
    line.writeLine(stderr);  // One unformatted write, no allocation, no log sink.
}

}  // namespace

void setAssertionHandler(AssertionHandler handler) noexcept {
    g_assertionHandler.store(handler, std::memory_order_release);
}

namespace detail {

void assertionFailed(const char* expression, const char* file, std::uint32_t line) noexcept {
    const AssertionInfo info{.expression = expression, .file = file, .line = line};
    const AssertionHandler handler = g_assertionHandler.load(std::memory_order_acquire);
    if (handler != nullptr) {
        handler(info);
    } else {
        defaultAssertionHandler(info);
    }
    std::abort();  // Always, after the handler returns (§6.3).
}

}  // namespace detail
}  // namespace arnsf::core
