# SPDX-License-Identifier: Apache-2.0
#
# Runs the log concurrency probe and checks that every stderr line is whole
# (M0-AC-14). Inputs: PROBE, THREADS, LINES_PER_THREAD.

execute_process(
    COMMAND "${PROBE}" "${THREADS}" "${LINES_PER_THREAD}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE stdout_text
    ERROR_VARIABLE stderr_text)

if(NOT result EQUAL 0)
    message(FATAL_ERROR "probe failed with result '${result}'")
endif()

string(REPLACE "\r\n" "\n" stderr_text "${stderr_text}")
string(REGEX MATCHALL "[^\n]*\n" lines "${stderr_text}")
list(LENGTH lines count)
math(EXPR expected "${THREADS} * ${LINES_PER_THREAD}")
if(NOT count EQUAL expected)
    message(FATAL_ERROR "expected ${expected} lines, got ${count}")
endif()

set(payload "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX")
set(bad 0)
foreach(line IN LISTS lines)
    if(NOT line MATCHES "^ARNSF \\[INFO\\] probe t=[A-Z] seq=[0-9]+ payload=${payload}\n$")
        math(EXPR bad "${bad} + 1")
        if(bad LESS 5)
            message(STATUS "malformed line: [${line}]")
        endif()
    endif()
endforeach()

if(bad GREATER 0)
    message(FATAL_ERROR "${bad} of ${count} lines are malformed (interleaved output)")
endif()
message(STATUS "all ${count} lines are whole")
