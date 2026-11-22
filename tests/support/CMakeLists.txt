# SPDX-License-Identifier: Apache-2.0
#
# Test support (TECHNICAL_SPECIFICATION §10.4–§10.6). Linked only into test
# executables, never into libs/.

include(ArnsfTesting)

# Crash-dialog suppression, abort observer, deterministic RNG, approximate helpers,
# exact arithmetic oracle (G-7 regression tests).
add_library(arnsf_test_support STATIC src/crash_handling.cpp src/exact.cpp)
target_include_directories(arnsf_test_support PUBLIC include)
target_link_libraries(arnsf_test_support PUBLIC arnsf::core arnsf::math)
arnsf_apply_build_flags(arnsf_test_support)

# Catch2 main that suppresses Windows crash dialogs before running tests.
add_library(arnsf_test_main STATIC src/catch_main.cpp)
target_link_libraries(arnsf_test_main PUBLIC Catch2::Catch2 arnsf_test_support)
arnsf_apply_build_flags(arnsf_test_main)

# Allocation counter: replaces the global operator new/delete. An OBJECT library,
# so its definitions are always linked into the executables that use it.
add_library(arnsf_alloc_counter OBJECT src/alloc_counter.cpp)
target_include_directories(arnsf_alloc_counter PUBLIC include)
target_compile_features(arnsf_alloc_counter PUBLIC cxx_std_23)
arnsf_apply_build_flags(arnsf_alloc_counter)

arnsf_add_catch_test(arnsf_support_tests
    SOURCES tests/test_rng.cpp tests/test_exact.cpp
    LABELS support)

arnsf_add_catch_test(arnsf_alloc_counter_tests
    SOURCES tests/test_alloc_counter.cpp
    LINK arnsf_alloc_counter
    LABELS alloc)
