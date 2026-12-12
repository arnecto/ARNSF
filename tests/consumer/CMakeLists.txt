# SPDX-License-Identifier: Apache-2.0
#
# Consumer project (TECHNICAL_SPECIFICATION §11.1, §11.3; ROADMAP M0-AC-06, M0-AC-08).
# A separate CMake project that uses ARNSF through add_subdirectory(), as a host
# application would. Not part of the main ARNSF build.
#
#   cmake -S tests/consumer -B <build> [-DARNSF_SOURCE_DIR=<path to ARNSF>]
#   cmake --build <build> && ctest --test-dir <build>
cmake_minimum_required(VERSION 3.28)

project(arnsf_consumer LANGUAGES CXX)

set(ARNSF_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../.." CACHE PATH "Path to the ARNSF source tree")
get_filename_component(_arnsf_source "${ARNSF_SOURCE_DIR}" ABSOLUTE)
message(STATUS "arnsf_consumer: using ARNSF from '${_arnsf_source}'")

# ARNSF is not the top-level project here: its tests are off by default, so no
# test or benchmark dependency is needed by this consumer.
add_subdirectory("${_arnsf_source}" arnsf)

enable_testing()

add_executable(arnsf_consumer main.cpp)
target_link_libraries(arnsf_consumer PRIVATE arnsf::core arnsf::math arnsf::geometry)
target_compile_definitions(arnsf_consumer PRIVATE "ARNSF_CONSUMER_CONFIG_NAME=\"$<CONFIG>\"")
add_test(NAME consumer.run COMMAND arnsf_consumer)

# Expected-failure build: a translation unit compiled with a different assertion
# level than arnsf_core must fail to link (§11.3 mismatch detection). The output
# must contain the MSVC LNK2038 report or the undefined check symbol.
add_executable(arnsf_consumer_config_mismatch EXCLUDE_FROM_ALL mismatch_probe.cpp)
target_link_libraries(arnsf_consumer_config_mismatch PRIVATE arnsf::core arnsf::math)
add_test(NAME consumer.config_mismatch_fails_to_link
    COMMAND "${CMAKE_COMMAND}" --build "${CMAKE_BINARY_DIR}"
            --target arnsf_consumer_config_mismatch --config $<CONFIG>)
set_tests_properties(consumer.config_mismatch_fails_to_link PROPERTIES
    TIMEOUT 300
    PASS_REGULAR_EXPRESSION "LNK2038[^\n]*arnsf_assert_level|arnsf_config_check_a[0-2]_p[01]")
