# SPDX-License-Identifier: Apache-2.0
#
# Development dependencies (ADR-013, ADR-017, ADR-023, DEPENDENCIES.md §2.1, §4).
# find_package() first; otherwise FetchContent pinned to a release archive with
# a SHA-256 hash. Library targets in libs/ never link these dependencies.

include(FetchContent)

if(ARNSF_BUILD_TESTS)
    FetchContent_Declare(Catch2
        URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.16.1.tar.gz
        URL_HASH SHA256=d16bd1b8b2364918bd472cb216394acb93bde6784890df0d91bccfb3f28d777d
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        SYSTEM
        FIND_PACKAGE_ARGS 3 CONFIG)
    FetchContent_MakeAvailable(Catch2)
endif()

# ADR-017: Google Benchmark is searched for or fetched only when benchmarks are
# enabled; with ARNSF_BUILD_BENCHMARKS=OFF nothing below runs.
if(ARNSF_BUILD_BENCHMARKS)
    set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
    set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
    set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
    set(BENCHMARK_INSTALL_DOCS OFF CACHE BOOL "" FORCE)
    set(BENCHMARK_ENABLE_WERROR OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(benchmark
        URL https://github.com/google/benchmark/archive/refs/tags/v1.9.5.tar.gz
        URL_HASH SHA256=9631341c82bac4a288bef951f8b26b41f69021794184ece969f8473977eaa340
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        SYSTEM
        FIND_PACKAGE_ARGS 1.9 CONFIG)
    FetchContent_MakeAvailable(benchmark)
endif()
