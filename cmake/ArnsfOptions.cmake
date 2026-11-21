# SPDX-License-Identifier: Apache-2.0
#
# ARNSF build options (TECHNICAL_SPECIFICATION §11.2).

option(ARNSF_BUILD_TESTS "Build ARNSF's own tests (requires Catch2 v3)" ${PROJECT_IS_TOP_LEVEL})
option(ARNSF_BUILD_BENCHMARKS "Build benchmarks (optional; requires Google Benchmark, ADR-017)" OFF)
option(ARNSF_BUILD_EXAMPLES "Build headless examples (none exist in M0)" ${PROJECT_IS_TOP_LEVEL})

set(ARNSF_ASSERT_LEVEL "" CACHE STRING
    "Assertion level 0, 1 or 2; empty = per-configuration default (Debug 2, otherwise 0)")
set_property(CACHE ARNSF_ASSERT_LEVEL PROPERTY STRINGS "" 0 1 2)

option(ARNSF_ENABLE_PROFILING "Header-affecting profiling switch (no profiler backend in M0)" OFF)
option(ARNSF_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
set(ARNSF_SANITIZERS "" CACHE STRING "Sanitizers for GCC/Clang, e.g. address;undefined")
option(ARNSF_ENABLE_NATIVE_ARCH "Optimize for the build machine (local experiments only)" OFF)
option(ARNSF_DISABLE_EXCEPTIONS "GCC/Clang only: build libs/* and the smoke test with -fno-exceptions" OFF)

# Informational only: lets benchmark metadata record the CMake preset name
# (TECHNICAL_SPECIFICATION §9.8). Presets set it to ${presetName}.
set(ARNSF_PRESET_NAME "" CACHE STRING "Name of the CMake preset used to configure (benchmark metadata)")

if(NOT ARNSF_ASSERT_LEVEL STREQUAL "" AND NOT ARNSF_ASSERT_LEVEL MATCHES "^[012]$")
    message(FATAL_ERROR "ARNSF_ASSERT_LEVEL must be empty, 0, 1 or 2 (got '${ARNSF_ASSERT_LEVEL}')")
endif()

if(ARNSF_DISABLE_EXCEPTIONS)
    if(MSVC)
        message(FATAL_ERROR "ARNSF_DISABLE_EXCEPTIONS is supported only with GCC and Clang "
                            "(TECHNICAL_SPECIFICATION §6.5)")
    endif()
    if(ARNSF_BUILD_TESTS)
        message(FATAL_ERROR "ARNSF_DISABLE_EXCEPTIONS requires ARNSF_BUILD_TESTS=OFF: "
                            "Catch2 tests are not built without exceptions (§6.5)")
    endif()
endif()
