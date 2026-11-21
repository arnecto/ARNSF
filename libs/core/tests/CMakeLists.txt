# SPDX-License-Identifier: Apache-2.0
#
# arnsf::core tests (TECHNICAL_SPECIFICATION §10.3; ROADMAP M0-AC-07, -08, -12 … -15).

include(ArnsfTesting)

arnsf_add_catch_test(arnsf_core_tests
    SOURCES
        test_assert.cpp
        test_config.cpp
        test_error.cpp
        test_fp_contraction.cpp
        test_handle.cpp
        test_log.cpp
    LINK arnsf::core
    LABELS core)

# Expected configuration for the configuration-propagation test (M0-AC-08):
# the configuration name, and the explicit level if one was set.
target_compile_definitions(arnsf_core_tests PRIVATE
    "ARNSF_TEST_CONFIG_NAME=\"$<CONFIG>\""
    "ARNSF_TEST_EXPLICIT_ASSERT_LEVEL=\"${ARNSF_ASSERT_LEVEL}\"")

# Allocation tests: separate executable with the replaced operator new (label alloc).
arnsf_add_catch_test(arnsf_core_alloc_tests
    SOURCES alloc/test_core_allocations.cpp
    LINK arnsf::core arnsf_alloc_counter
    LABELS "core;alloc")

# Concurrent logging through the default sink must produce whole lines (M0-AC-14).
add_executable(arnsf_log_concurrency_probe log_concurrency_probe.cpp)
target_link_libraries(arnsf_log_concurrency_probe PRIVATE arnsf::core arnsf_test_support)
arnsf_apply_build_flags(arnsf_log_concurrency_probe)
add_test(NAME arnsf_log_concurrency
    COMMAND "${CMAKE_COMMAND}"
            "-DPROBE=$<TARGET_FILE:arnsf_log_concurrency_probe>"
            -DTHREADS=2 -DLINES_PER_THREAD=500
            -P "${CMAKE_CURRENT_SOURCE_DIR}/check_log_lines.cmake")
set_tests_properties(arnsf_log_concurrency PROPERTIES TIMEOUT 120 LABELS core)
