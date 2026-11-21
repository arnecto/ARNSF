// SPDX-License-Identifier: Apache-2.0
//
// Handle and HandleTable (TECHNICAL_SPECIFICATION §4.2, M0-AC-15).

#include <arnsf/core/handle.hpp>
#include <arnsf/core/handle_table.hpp>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <functional>
#include <type_traits>
#include <unordered_set>

namespace arnsf::core::detail {
// Test-only access declared by handle_table.hpp (generation overflow).
struct HandleTableTestAccess {
    template <class Tag>
    static void setGeneration(HandleTable<Tag>& table, std::uint32_t index, std::uint32_t generation) {
        table.m_slots[index].generation = generation;
    }
};
}  // namespace arnsf::core::detail

namespace {
struct BodyTag {};
struct ShapeTag {};
using BodyId = arnsf::core::Handle<BodyTag>;
using ShapeId = arnsf::core::Handle<ShapeTag>;
using BodyTable = arnsf::core::HandleTable<BodyTag>;
using arnsf::core::ErrorCode;
}  // namespace

static_assert(sizeof(BodyId) == 8);
static_assert(std::is_trivially_copyable_v<BodyId>);
static_assert(!std::is_convertible_v<BodyId, ShapeId>);
static_assert(!std::is_convertible_v<ShapeId, BodyId>);
static_assert(!std::is_constructible_v<BodyId, ShapeId>);
static_assert(std::is_invocable_r_v<std::size_t, std::hash<BodyId>, BodyId>);

TEST_CASE("Default handle is invalid", "[handle]") {
    const BodyId none{};
    REQUIRE(none.index == arnsf::core::kInvalidHandleIndex);
    REQUIRE(none.generation == 0);
    BodyTable table;
    REQUIRE_FALSE(table.isValid(none));
    REQUIRE(table.allocate().has_value());
    REQUIRE_FALSE(table.isValid(none));
}

TEST_CASE("Handles are hashable", "[handle]") {
    std::unordered_set<BodyId> set;
    set.insert(BodyId{1, 1});
    set.insert(BodyId{1, 2});
    set.insert(BodyId{1, 1});
    REQUIRE(set.size() == 2);
}

TEST_CASE("HandleTable: allocation issues generation 1, never 0", "[handle]") {
    BodyTable table;
    const auto a = table.allocate();
    const auto b = table.allocate();
    REQUIRE(a.has_value());
    REQUIRE(b.has_value());
    REQUIRE(a->index == 0);
    REQUIRE(b->index == 1);
    REQUIRE(a->generation == 1);
    REQUIRE(b->generation == 1);
    REQUIRE(table.size() == 2);
    REQUIRE(table.isValid(*a));
    REQUIRE(table.slotIndex(*b) == 1);
}

TEST_CASE("HandleTable: release then reallocate increments the generation", "[handle]") {
    BodyTable table;
    const BodyId first = *table.allocate();
    REQUIRE(table.release(first).has_value());
    REQUIRE_FALSE(table.isValid(first));  // stale
    const BodyId second = *table.allocate();
    REQUIRE(second.index == first.index);
    REQUIRE(second.generation == first.generation + 1);
    REQUIRE(table.isValid(second));
    REQUIRE_FALSE(table.isValid(first));
}

TEST_CASE("HandleTable: releasing a stale or foreign handle returns StaleHandle", "[handle]") {
    BodyTable table;
    const BodyId h = *table.allocate();
    REQUIRE(table.release(h).has_value());
    const auto again = table.release(h);
    REQUIRE_FALSE(again.has_value());
    REQUIRE(again.error().code == ErrorCode::StaleHandle);
    REQUIRE(again.error().context == h.index);

    const auto outOfRange = table.release(BodyId{57, 1});
    REQUIRE_FALSE(outOfRange.has_value());
    REQUIRE(outOfRange.error().code == ErrorCode::StaleHandle);

    REQUIRE_FALSE(table.release(BodyId{}).has_value());
}

TEST_CASE("HandleTable: exhausting the maximum index count returns CapacityExceeded", "[handle]") {
    BodyTable table(3);
    REQUIRE(table.maxIndexCount() == 3);
    const BodyId a = *table.allocate();
    REQUIRE(table.allocate().has_value());
    REQUIRE(table.allocate().has_value());
    const auto full = table.allocate();
    REQUIRE_FALSE(full.has_value());
    REQUIRE(full.error().code == ErrorCode::CapacityExceeded);
    // Releasing frees a slot for reuse.
    REQUIRE(table.release(a).has_value());
    REQUIRE(table.allocate().has_value());
    REQUIRE(table.slotCount() == 3);
}

TEST_CASE("HandleTable: a slot at the maximum generation is retired on release", "[handle]") {
    BodyTable table;
    const BodyId first = *table.allocate();
    REQUIRE(table.release(first).has_value());
    // Pretend the slot has been reused 2^32 - 2 times.
    arnsf::core::detail::HandleTableTestAccess::setGeneration(table, first.index, 0xFFFF'FFFEu);

    const BodyId last = *table.allocate();
    REQUIRE(last.index == first.index);
    REQUIRE(last.generation == 0xFFFF'FFFFu);
    REQUIRE(table.release(last).has_value());

    // The slot is retired: the next allocation uses a new slot.
    const BodyId next = *table.allocate();
    REQUIRE(next.index != first.index);
    REQUIRE(next.generation == 1);
    REQUIRE_FALSE(table.isValid(last));
    REQUIRE(table.release(last).error().code == ErrorCode::StaleHandle);
}
