// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Allocation counter for tests (TECHNICAL_SPECIFICATION §10.6).
///
/// Linking `arnsf_alloc_counter` into a test executable replaces every
/// replaceable global `operator new` / `operator delete` form (scalar, array,
/// aligned, nothrow). Allocations are counted per thread. Tests using it carry
/// the CTest label `alloc` and are excluded from sanitizer runs.

#include <cstdint>

namespace arnsf_test {

/// Counts the allocations made on the current thread while it is alive.
class AllocationScope {
public:
    AllocationScope() noexcept;
    AllocationScope(const AllocationScope&) = delete;
    AllocationScope& operator=(const AllocationScope&) = delete;
    ~AllocationScope() = default;

    /// Number of `operator new` calls on this thread since construction.
    [[nodiscard]] std::uint64_t allocations() const noexcept;

private:
    std::uint64_t m_start;
};

}  // namespace arnsf_test
