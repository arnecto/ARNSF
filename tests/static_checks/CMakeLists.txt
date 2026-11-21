# SPDX-License-Identifier: Apache-2.0
#
# Static source checks as a CTest test (TECHNICAL_SPECIFICATION §11.5, M0-AC-10).
# The same script runs as a step of the static-checks CI job.

find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME static_source_checks
        COMMAND Python3::Interpreter -I "${PROJECT_SOURCE_DIR}/tools/check_sources.py"
                --root "${PROJECT_SOURCE_DIR}")
    set_tests_properties(static_source_checks PROPERTIES TIMEOUT 60 LABELS static)

    # Self-test: the checker must report the violations planted in fixtures/.
    # PASS_REGULAR_EXPRESSION ignores the (non-zero) exit code; the output must
    # name each planted violation.
    add_test(NAME static_source_checks_selftest
        COMMAND Python3::Interpreter -I "${PROJECT_SOURCE_DIR}/tools/check_sources.py"
                --root "${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
    set_tests_properties(static_source_checks_selftest PROPERTIES
        TIMEOUT 60
        LABELS static
        PASS_REGULAR_EXPRESSION
            "violations.cpp:3: include: module 'core' may not include arnsf/math/.*violations.cpp:9: forbidden: 'throw'.*violations.cpp:11: forbidden: 'malloc'.*violations.cpp:12: forbidden: 'malloc'")
else()
    message(STATUS "ARNSF: Python 3 not found; static_source_checks test not registered "
                   "(the static-checks CI job always runs it)")
endif()
