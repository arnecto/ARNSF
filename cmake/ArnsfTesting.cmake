# SPDX-License-Identifier: Apache-2.0
#
# Helpers for ARNSF's own tests (TECHNICAL_SPECIFICATION §10.3).

# arnsf_add_catch_test(<name> SOURCES ... [LINK ...] [LABELS ...])
# Creates a Catch2 test executable (with ARNSF's test main) registered as one
# CTest test named <name>.
function(arnsf_add_catch_test name)
    cmake_parse_arguments(ARG "" "" "SOURCES;LINK;LABELS" ${ARGN})
    add_executable(${name} ${ARG_SOURCES})
    target_link_libraries(${name} PRIVATE arnsf_test_main ${ARG_LINK})
    arnsf_apply_build_flags(${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES TIMEOUT 300)
    if(ARG_LABELS)
        set_tests_properties(${name} PROPERTIES LABELS "${ARG_LABELS}")
    endif()
endfunction()
