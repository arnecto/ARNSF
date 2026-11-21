// SPDX-License-Identifier: Apache-2.0
#pragma once

/// @file
/// Slot table issuing generational handles (TECHNICAL_SPECIFICATION §4.2, ADR-008).
/// It stores no objects: owners keep their own data and use the table for
/// allocation, release, validity checks and index lookup.

#include <arnsf/core/assert.hpp>
#include <arnsf/core/config.hpp>
#include <arnsf/core/error.hpp>
#include <arnsf/core/handle.hpp>

#include <cstddef>
#include <cstdint>
#include <expected>
#include <vector>

namespace arnsf::core {

namespace detail {
/// Test-only access to internal state (generation overflow tests). Declared here,
/// defined only by ARNSF's own tests; not part of the API.
struct HandleTableTestAccess;
}  // namespace detail

template <class Tag>
class HandleTable {
public:
    using HandleType = Handle<Tag>;

    /// Upper bound for the maximum index count: indices `0 … 0xFFFF'FFFE`.
    static constexpr std::uint32_t kMaxIndexCount = 0xFFFF'FFFFu;

    /// Creates an empty table that issues at most `maxIndexCount` distinct indices.
    explicit HandleTable(std::uint32_t maxIndexCount = kMaxIndexCount) noexcept : m_maxIndexCount(maxIndexCount) {}

    /// Issues a handle: reuses a released slot (generation + 1) or appends a new
    /// slot (generation 1). Returns `ErrorCode::CapacityExceeded` when no free slot
    /// exists and the maximum index count is reached. May allocate when growing.
    [[nodiscard]] Result<HandleType> allocate() {
        if (!m_freeSlots.empty()) {
            const std::uint32_t index = m_freeSlots.back();
            m_freeSlots.pop_back();
            Slot& slot = m_slots[index];
            ++slot.generation;
            slot.state = SlotState::Live;
            ++m_liveCount;
            return HandleType{index, slot.generation};
        }
        if (m_slots.size() >= m_maxIndexCount) {
            return std::unexpected(Error{.code = ErrorCode::CapacityExceeded,
                                         .moduleCode = 0,
                                         .context = kNoContext,
                                         .message = "HandleTable: maximum index count reached"});
        }
        m_slots.push_back(Slot{1, SlotState::Live});
        // Keep release() allocation-free: the free list can always hold every slot.
        m_freeSlots.reserve(m_slots.size());
        ++m_liveCount;
        return HandleType{static_cast<std::uint32_t>(m_slots.size() - 1), 1};
    }

    /// Releases a live handle. Returns `ErrorCode::StaleHandle` (context = index)
    /// if `handle` is not live. A slot whose generation has reached `0xFFFF'FFFF`
    /// is retired permanently instead of being reused. Never allocates.
    [[nodiscard]] Result<void> release(HandleType handle) noexcept {
        if (!isValid(handle)) {
            return std::unexpected(Error{.code = ErrorCode::StaleHandle,
                                         .moduleCode = 0,
                                         .context = handle.index,
                                         .message = "HandleTable: handle is not live"});
        }
        Slot& slot = m_slots[handle.index];
        --m_liveCount;
        if (slot.generation == kMaxGeneration) {
            slot.state = SlotState::Retired;
        } else {
            slot.state = SlotState::Free;
            m_freeSlots.push_back(handle.index);  // Capacity reserved in allocate().
        }
        return {};
    }

    /// True if `handle` refers to a live slot of this table.
    [[nodiscard]] bool isValid(HandleType handle) const noexcept {
        if (handle.index >= m_slots.size()) {
            return false;
        }
        const Slot& slot = m_slots[handle.index];
        return slot.state == SlotState::Live && slot.generation == handle.generation;
    }

    /// Index of a live handle's slot. Precondition: `isValid(handle)` (asserted).
    [[nodiscard]] std::uint32_t slotIndex(HandleType handle) const {
        ARNSF_ASSERT(isValid(handle));
        return handle.index;
    }

    /// Number of live handles.
    [[nodiscard]] std::size_t size() const noexcept { return m_liveCount; }

    /// Number of slots ever created (live, free or retired).
    [[nodiscard]] std::size_t slotCount() const noexcept { return m_slots.size(); }

    /// The maximum index count given at construction.
    [[nodiscard]] std::uint32_t maxIndexCount() const noexcept { return m_maxIndexCount; }

private:
    friend struct detail::HandleTableTestAccess;

    static constexpr std::uint32_t kMaxGeneration = 0xFFFF'FFFFu;

    enum class SlotState : std::uint8_t { Live, Free, Retired };

    struct Slot {
        std::uint32_t generation;
        SlotState state;
    };

    std::vector<Slot> m_slots;
    std::vector<std::uint32_t> m_freeSlots;
    std::size_t m_liveCount = 0;
    std::uint32_t m_maxIndexCount;
};

}  // namespace arnsf::core
