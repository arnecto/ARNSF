// SPDX-License-Identifier: Apache-2.0
//
// Allocation counter self-tests (TECHNICAL_SPECIFICATION §10.6, M0-AC-21).

#include <arnsf_test/alloc_counter.hpp>

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <thread>
#include <vector>

namespace {
// Over-aligned type: `new` uses the std::align_val_t overloads.
struct alignas(64) OverAligned {
    std::byte payload[64];
};

// Optimizers may elide new-expressions whose result is unobservable (allowed
// since C++14). Publishing the pointer through a volatile keeps every
// allocation in these tests observable.
const void* volatile g_escape = nullptr;
void escape(const void* p) {
    g_escape = p;
}
}  // namespace

TEST_CASE("AllocationScope: empty scope counts zero", "[alloc]") {
    const arnsf_test::AllocationScope scope;
    REQUIRE(scope.allocations() == 0);
}

TEST_CASE("AllocationScope: scalar new counts one", "[alloc]") {
    const arnsf_test::AllocationScope scope;
    auto value = std::make_unique<int>(42);
    escape(value.get());
    REQUIRE(scope.allocations() == 1);
    REQUIRE(*value == 42);
}

TEST_CASE("AllocationScope: array new counts one", "[alloc]") {
    const arnsf_test::AllocationScope scope;
    auto values = std::make_unique<int[]>(16);
    escape(values.get());
    REQUIRE(scope.allocations() == 1);
    values[0] = 1;
}

TEST_CASE("AllocationScope: aligned new is counted", "[alloc]") {
    const arnsf_test::AllocationScope scope;
    auto value = std::make_unique<OverAligned>();
    escape(value.get());
    REQUIRE(scope.allocations() == 1);
    REQUIRE(reinterpret_cast<std::uintptr_t>(value.get()) % 64 == 0);
}

TEST_CASE("AllocationScope: nothrow new is counted", "[alloc]") {
    const arnsf_test::AllocationScope scope;
    int* value = new (std::nothrow) int(7);
    escape(value);
    REQUIRE(value != nullptr);
    REQUIRE(scope.allocations() == 1);
    delete value;
}

TEST_CASE("AllocationScope: vector growth beyond capacity is counted", "[alloc]") {
    std::vector<int> values;
    values.reserve(4);
    const arnsf_test::AllocationScope scope;
    for (int i = 0; i < 4; ++i) {
        values.push_back(i);
    }
    REQUIRE(scope.allocations() == 0);  // within capacity
    values.push_back(4);                // beyond capacity
    REQUIRE(scope.allocations() >= 1);
}

TEST_CASE("AllocationScope: counts per thread", "[alloc]") {
    const arnsf_test::AllocationScope scope;
    std::uint64_t otherThreadCount = 0;
    std::thread worker;
    {
        // std::thread may allocate on this thread when it is created; measure only
        // what happens inside the worker.
        worker = std::thread([&otherThreadCount] {
            const arnsf_test::AllocationScope inner;
            auto value = std::make_unique<int>(1);
            escape(value.get());
            otherThreadCount = inner.allocations();
        });
    }
    const std::uint64_t beforeJoin = scope.allocations();
    worker.join();
    REQUIRE(otherThreadCount == 1);
    REQUIRE(scope.allocations() == beforeJoin);  // worker allocations not attributed here
}
