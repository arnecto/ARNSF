// SPDX-License-Identifier: Apache-2.0
//
// Replacement of the global allocation functions for allocation-counting tests
// (TECHNICAL_SPECIFICATION §10.6). Test-only; never linked into libs/.

#include <arnsf_test/alloc_counter.hpp>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>

namespace {

thread_local std::uint64_t t_allocationCount = 0;

void* allocate(std::size_t size) noexcept {
    ++t_allocationCount;
    return std::malloc(size == 0 ? 1 : size);
}

void* allocateAligned(std::size_t size, std::align_val_t alignment) noexcept {
    ++t_allocationCount;
    const auto align = static_cast<std::size_t>(alignment);
    const std::size_t bytes = size == 0 ? align : size;
#if defined(_MSC_VER)
    return _aligned_malloc(bytes, align);
#else
    const std::size_t rounded = (bytes + align - 1) / align * align;  // aligned_alloc requirement
    return std::aligned_alloc(align, rounded);
#endif
}

void deallocate(void* p) noexcept {
    std::free(p);
}

void deallocateAligned(void* p) noexcept {
#if defined(_MSC_VER)
    _aligned_free(p);
#else
    std::free(p);
#endif
}

}  // namespace

namespace arnsf_test {

AllocationScope::AllocationScope() noexcept : m_start(t_allocationCount) {}

std::uint64_t AllocationScope::allocations() const noexcept {
    return t_allocationCount - m_start;
}

}  // namespace arnsf_test

// --- Replaceable global allocation functions --------------------------------

void* operator new(std::size_t size) {
    if (void* p = allocate(size)) {
        return p;
    }
    throw std::bad_alloc();  // arnsf-check: allow throw — test support, required by operator new
}
void* operator new[](std::size_t size) {
    if (void* p = allocate(size)) {
        return p;
    }
    throw std::bad_alloc();  // arnsf-check: allow throw — test support, required by operator new
}
void* operator new(std::size_t size, std::align_val_t alignment) {
    if (void* p = allocateAligned(size, alignment)) {
        return p;
    }
    throw std::bad_alloc();  // arnsf-check: allow throw — test support, required by operator new
}
void* operator new[](std::size_t size, std::align_val_t alignment) {
    if (void* p = allocateAligned(size, alignment)) {
        return p;
    }
    throw std::bad_alloc();  // arnsf-check: allow throw — test support, required by operator new
}
void* operator new(std::size_t size, const std::nothrow_t&) noexcept {
    return allocate(size);
}
void* operator new[](std::size_t size, const std::nothrow_t&) noexcept {
    return allocate(size);
}
void* operator new(std::size_t size, std::align_val_t alignment, const std::nothrow_t&) noexcept {
    return allocateAligned(size, alignment);
}
void* operator new[](std::size_t size, std::align_val_t alignment, const std::nothrow_t&) noexcept {
    return allocateAligned(size, alignment);
}

void operator delete(void* p) noexcept {
    deallocate(p);
}
void operator delete[](void* p) noexcept {
    deallocate(p);
}
void operator delete(void* p, std::size_t) noexcept {
    deallocate(p);
}
void operator delete[](void* p, std::size_t) noexcept {
    deallocate(p);
}
void operator delete(void* p, std::align_val_t) noexcept {
    deallocateAligned(p);
}
void operator delete[](void* p, std::align_val_t) noexcept {
    deallocateAligned(p);
}
void operator delete(void* p, std::size_t, std::align_val_t) noexcept {
    deallocateAligned(p);
}
void operator delete[](void* p, std::size_t, std::align_val_t) noexcept {
    deallocateAligned(p);
}
void operator delete(void* p, const std::nothrow_t&) noexcept {
    deallocate(p);
}
void operator delete[](void* p, const std::nothrow_t&) noexcept {
    deallocate(p);
}
void operator delete(void* p, std::align_val_t, const std::nothrow_t&) noexcept {
    deallocateAligned(p);
}
void operator delete[](void* p, std::align_val_t, const std::nothrow_t&) noexcept {
    deallocateAligned(p);
}
