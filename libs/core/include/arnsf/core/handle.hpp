// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Generational handle (TECHNICAL_SPECIFICATION §4.2, ADR-008).

#include <arnsf/core/config.hpp>

#include <cstddef>
#include <cstdint>
#include <functional>

namespace arnsf::core {

/// Index value of an invalid (default-constructed) handle.
inline constexpr std::uint32_t kInvalidHandleIndex = 0xFFFF'FFFFu;

/// Reference to an object owned by an ARNSF container.
///
/// - A default-constructed handle is invalid (`index == kInvalidHandleIndex`,
///   `generation == 0`); generation 0 is never issued to a live object.
/// - Handles with different `Tag` types are distinct, non-convertible types.
/// - Validity is decided by the owning table (`HandleTable::isValid`).
template <class Tag>
struct Handle {
    std::uint32_t index = kInvalidHandleIndex;  ///< Slot in the owner's table.
    std::uint32_t generation = 0;               ///< Incremented when the slot is reused.

    [[nodiscard]] friend constexpr bool operator==(const Handle&, const Handle&) noexcept = default;
};

}  // namespace arnsf::core

// Specializing std::hash for a program-defined type is explicitly permitted.
// NOLINTBEGIN(bugprone-std-namespace-modification)
namespace std {
/// Hash support so handles can be stored in hash containers of host applications.
template <class Tag>
struct hash<arnsf::core::Handle<Tag>> {
    [[nodiscard]] std::size_t operator()(const arnsf::core::Handle<Tag>& handle) const noexcept {
        const std::uint64_t key = (static_cast<std::uint64_t>(handle.generation) << 32U) | handle.index;
        return std::hash<std::uint64_t>{}(key);
    }
};
}  // namespace std
// NOLINTEND(bugprone-std-namespace-modification)
