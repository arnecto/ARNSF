# SPDX-License-Identifier: Apache-2.0
#
# Configure-time compile tests for <arnsf/math/euler.hpp> (TECHNICAL_SPECIFICATION §8.4.5,
# §8.4.7; as FP1 of §8.5). The header must refuse fast-math: each probe below is compiled
# with a fast-math flag and must FAIL with the header's own #error text. A control probe
# without the flag must compile, so a failure cannot come from a broken probe.
# A failed expectation stops the configuration.
#
# FLT_EVAL_METHOD != 0 cannot be produced with MSVC x64 (it always uses SSE). With GCC or
# Clang it is produced by x87 code generation (-m32 -mfpmath=387 -mno-sse), which needs a
# 32-bit capable toolchain. The check below is self-validating: it runs only if a probe confirms
# that these flags really give FLT_EVAL_METHOD != 0; otherwise it is skipped with a message.

set(_arnsf_euler_probe "${CMAKE_CURRENT_LIST_DIR}/config/euler_config_probe.cpp")
set(_arnsf_euler_includes
    "${PROJECT_SOURCE_DIR}/libs/core/include;${PROJECT_SOURCE_DIR}/libs/math/include")
set(_arnsf_euler_base_defs -DARNSF_ASSERT_LEVEL=0 -DARNSF_ENABLE_PROFILING=0)

# arnsf_euler_probe(<label> <expect: PASS|FAIL> <message regex> [DEFINITIONS/flags...])
# For FAIL the compiler output must match the regex (the specific diagnostic of the header).
function(arnsf_euler_probe label expect messageRegex)
    set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)  # compile only: never linked or run
    set(_workdir "${CMAKE_CURRENT_BINARY_DIR}/euler_config_checks/${label}")
    try_compile(_compiled "${_workdir}"
        SOURCES "${_arnsf_euler_probe}"
        CMAKE_FLAGS "-DINCLUDE_DIRECTORIES=${_arnsf_euler_includes}"
        COMPILE_DEFINITIONS ${_arnsf_euler_base_defs} ${ARGN}
        OUTPUT_VARIABLE _output
        CXX_STANDARD 23
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF)
    if(expect STREQUAL "PASS")
        if(NOT _compiled)
            message(FATAL_ERROR "euler.hpp configuration check '${label}': expected to compile, but failed:\n${_output}")
        endif()
    else()
        if(_compiled)
            message(FATAL_ERROR "euler.hpp configuration check '${label}': expected a compile error, but it compiled")
        endif()
        if(NOT _output MATCHES "${messageRegex}")
            message(FATAL_ERROR "euler.hpp configuration check '${label}': failed, but not with the header's own message:\n${_output}")
        endif()
    endif()
    message(STATUS "euler.hpp configuration check '${label}': ${expect} as expected")
endfunction()

arnsf_euler_probe(control PASS "")
if(MSVC)
    arnsf_euler_probe(fp_fast FAIL "fast-math and finite-math-only are not supported" /fp:fast)
else()
    arnsf_euler_probe(ffast_math FAIL "fast-math and finite-math-only are not supported" -ffast-math)
    arnsf_euler_probe(ffinite_math_only FAIL "fast-math and finite-math-only are not supported" -ffinite-math-only)
endif()

# long double: rejected unless it is an IEEE binary with 24 or 53 digits (it is rejected with
# GCC and Clang on x86-64, where it has 64; MSVC's long double is a 53-digit double).
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
try_compile(_ld_is_double "${CMAKE_CURRENT_BINARY_DIR}/euler_config_checks/ld_digits"
    SOURCES "${CMAKE_CURRENT_LIST_DIR}/config/long_double_digits_probe.cpp"
    CXX_STANDARD 23)
unset(CMAKE_TRY_COMPILE_TARGET_TYPE)
if(_ld_is_double)
    arnsf_euler_probe(long_double_53_digits PASS "" -DARNSF_PROBE_LONG_DOUBLE)
else()
    arnsf_euler_probe(long_double_other_digits FAIL "requires IEEE-754 binary32 or binary64" -DARNSF_PROBE_LONG_DOUBLE)
endif()

# FLT_EVAL_METHOD != 0 (x87), where the toolchain can produce it.
if(NOT MSVC)
    set(_arnsf_x87_flags -m32 -mfpmath=387 -mno-sse)
    set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
    try_compile(_x87_possible "${CMAKE_CURRENT_BINARY_DIR}/euler_config_checks/x87_probe"
        SOURCES "${CMAKE_CURRENT_LIST_DIR}/config/eval_method_probe.cpp"
        COMPILE_DEFINITIONS ${_arnsf_x87_flags}
        CXX_STANDARD 23)
    unset(CMAKE_TRY_COMPILE_TARGET_TYPE)
    if(_x87_possible)
        arnsf_euler_probe(x87_eval_method FAIL "requires FLT_EVAL_METHOD == 0" ${_arnsf_x87_flags})
    else()
        message(STATUS "euler.hpp configuration check 'x87_eval_method': skipped (this toolchain cannot produce FLT_EVAL_METHOD != 0)")
    endif()
endif()
