// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Deterministic, cross-platform random numbers for tests (TECHNICAL_SPECIFICATION §10.5).
///
/// - Engine: `std::mt19937_64` (output sequence specified by the C++ standard).
/// - Uniform double in [0, 1): high 53 bits of one output times 2⁻⁵³.
/// - Uniform integer in [0, n): rejection sampling, no modulo bias.
/// - No `std::*_distribution` and no transcendental functions, so seeded inputs
///   are identical on every platform (given FP contraction is disabled).

#include <cstdint>
#include <random>

namespace arnsf_test {

class DeterministicRng {
public:
    explicit DeterministicRng(std::uint64_t seed) : m_engine(seed) {}

    /// Next raw engine output.
    std::uint64_t nextU64() { return m_engine(); }

    /// Uniform double in [0, 1).
    double uniform01() { return static_cast<double>(m_engine() >> 11U) * 0x1.0p-53; }

    /// Uniform double in [a, b).
    double uniform(double a, double b) { return a + (b - a) * uniform01(); }

    /// Uniform integer in [0, n). Precondition: n > 0.
    std::uint64_t uniformInt(std::uint64_t n) {
        const std::uint64_t remainder = (UINT64_MAX % n + 1U) % n;  // 2^64 mod n
        if (remainder == 0U) {
            return m_engine() % n;  // 2^64 is a multiple of n: no bias.
        }
        const std::uint64_t limit = 0U - remainder;  // 2^64 − (2^64 mod n)
        std::uint64_t x = m_engine();
        while (x >= limit) {
            x = m_engine();
        }
        return x % n;
    }

private:
    std::mt19937_64 m_engine;
};

}  // namespace arnsf_test
