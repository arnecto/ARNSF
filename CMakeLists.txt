# SPDX-License-Identifier: Apache-2.0
#
# ARNSF — ARN Simulation Framework. Top-level build (TECHNICAL_SPECIFICATION §11).
cmake_minimum_required(VERSION 3.28)

project(ARNSF
    VERSION 0.0.0
    DESCRIPTION "ARN Simulation Framework"
    LANGUAGES CXX)

# Directory-scoped: applies to ARNSF's own directories only, also when ARNSF is
# consumed through add_subdirectory().
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# ARNSF uses headers, not C++20 modules (ADR-005): no module dependency scanning.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(ArnsfOptions)
include(ArnsfCompilerFlags)
include(ArnsfAddModule)

# Sanitizers must be set before any target (including fetched dependencies) is
# created so that everything in the build is instrumented consistently.
arnsf_apply_global_sanitizers()

if(ARNSF_BUILD_TESTS OR ARNSF_BUILD_BENCHMARKS OR ARNSF_DISABLE_EXCEPTIONS)
    enable_testing()
endif()

include(ArnsfDependencies)

# Library modules (ARCHITECTURE §2–§3). Only core, math and geometry exist so far.
add_subdirectory(libs/core)
add_subdirectory(libs/math)
add_subdirectory(libs/geometry)

# The framework-free smoke executable is built whenever tests are built and in
# the no-exceptions configuration (TECHNICAL_SPECIFICATION §6.5).
if(ARNSF_BUILD_TESTS OR ARNSF_DISABLE_EXCEPTIONS)
    add_subdirectory(tests/smoke)
endif()

if(ARNSF_BUILD_TESTS)
    add_subdirectory(tests/support)
    add_subdirectory(libs/core/tests)
    add_subdirectory(libs/math/tests)
    add_subdirectory(libs/geometry/tests)
    add_subdirectory(tests/termination)
    add_subdirectory(tests/static_checks)
endif()

if(ARNSF_BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()
