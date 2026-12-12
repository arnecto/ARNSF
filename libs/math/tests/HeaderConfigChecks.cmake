# SPDX-License-Identifier: Apache-2.0
#
# Configure-time compile tests of the floating-point configuration checks of ARNSF headers
# (TECHNICAL_SPECIFICATION §8.4.4, §8.4.5, §8.4.7; FP1 of §8.5.6.1). Used for euler.hpp and
# matrix4.hpp of math and fp_model.hpp of geometry. The header must refuse fast-math: each probe
# is compiled with a fast-math flag and must FAIL with the header's own #error text. A control
# probe without the flag must compile, so a failure cannot come from a broken probe. A failed expectation stops the
# configuration.
#
# FLT_EVAL_METHOD != 0 cannot be produced with MSVC x64 (it always uses SSE). With GCC or
# Clang it is produced by x87 code generation (-m32 -mfpmath=387 -mno-sse), which needs a
# 32-bit capable toolchain. The check runs only if a probe confirms that these flags really
# give FLT_EVAL_METHOD != 0; otherwise it is skipped with a message. With
# ARNSF_REQUIRE_X87_CHECK=ON (one Linux CI job) a skip is a configuration error instead.
#
# arnsf_header_config_checks(<module> <header, e.g. matrix4.hpp> <probe source file>
#                            [NO_LONG_DOUBLE])
# The probe source includes <arnsf/<module>/<header>> and, unless NO_LONG_DOUBLE is given, uses
# `long double` as the scalar type when ARNSF_PROBE_LONG_DOUBLE is defined.

option(ARNSF_REQUIRE_X87_CHECK "Fail the configuration if the x87 (FLT_EVAL_METHOD != 0) check cannot run" OFF)

set(_arnsf_cfg_includes
    "${PROJECT_SOURCE_DIR}/libs/core/include;${PROJECT_SOURCE_DIR}/libs/math/include;${PROJECT_SOURCE_DIR}/libs/geometry/include")
set(_arnsf_cfg_base_defs -DARNSF_ASSERT_LEVEL=0 -DARNSF_ENABLE_PROFILING=0)
set(_arnsf_cfg_dir "${CMAKE_CURRENT_LIST_DIR}")

# _arnsf_header_probe(<module/header> <probe> <label> <expect: PASS|FAIL> <message regex> [flags...])
# For FAIL the compiler output must match the regex (the specific diagnostic of the header).
function(_arnsf_header_probe header probe label expect messageRegex)
    set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)  # compile only: never linked or run
    get_filename_component(_stem "${header}" NAME_WE)
    set(_workdir "${CMAKE_CURRENT_BINARY_DIR}/${_stem}_config_checks/${label}")
    try_compile(_compiled "${_workdir}"
        SOURCES "${probe}"
        CMAKE_FLAGS "-DINCLUDE_DIRECTORIES=${_arnsf_cfg_includes}"
        COMPILE_DEFINITIONS ${_arnsf_cfg_base_defs} ${ARGN}
        OUTPUT_VARIABLE _output
        CXX_STANDARD 23
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF)
    if(expect STREQUAL "PASS")
        if(NOT _compiled)
            message(FATAL_ERROR "${header} configuration check '${label}': expected to compile, but failed:\n${_output}")
        endif()
    else()
        if(_compiled)
            message(FATAL_ERROR "${header} configuration check '${label}': expected a compile error, but it compiled")
        endif()
        if(NOT _output MATCHES "${messageRegex}")
            message(FATAL_ERROR "${header} configuration check '${label}': failed, but not with the header's own message:\n${_output}")
        endif()
    endif()
    message(STATUS "${header} configuration check '${label}': ${expect} as expected")
endfunction()

function(arnsf_header_config_checks module header probe)
    cmake_parse_arguments(PARSE_ARGV 3 ARG "NO_LONG_DOUBLE" "" "")
    get_filename_component(_stem "${header}" NAME_WE)
    # The diagnostics name the header, so a failure comes from this header's own check.
    set(_fast "arnsf/${module}/${header} requires IEEE arithmetic: fast-math and finite-math-only are not supported")
    set(_digits "arnsf/${module}/${header} requires IEEE-754 binary32 or binary64")
    set(_eval "arnsf/${module}/${header} requires FLT_EVAL_METHOD == 0")

    _arnsf_header_probe(${header} "${probe}" control PASS "")
    if(MSVC)
        _arnsf_header_probe(${header} "${probe}" fp_fast FAIL "${_fast}" /fp:fast)
    else()
        _arnsf_header_probe(${header} "${probe}" ffast_math FAIL "${_fast}" -ffast-math)
        _arnsf_header_probe(${header} "${probe}" ffinite_math_only FAIL "${_fast}" -ffinite-math-only)
    endif()

    if(NOT ARG_NO_LONG_DOUBLE)
        # long double: rejected unless it is an IEEE binary with 24 or 53 digits (it is rejected with
        # GCC and Clang on x86-64, where it has 64; MSVC's long double is a 53-digit double).
        set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
        try_compile(_ld_is_double "${CMAKE_CURRENT_BINARY_DIR}/${_stem}_config_checks/ld_digits"
            SOURCES "${_arnsf_cfg_dir}/config/long_double_digits_probe.cpp"
            CXX_STANDARD 23)
        unset(CMAKE_TRY_COMPILE_TARGET_TYPE)
        if(_ld_is_double)
            _arnsf_header_probe(${header} "${probe}" long_double_53_digits PASS "" -DARNSF_PROBE_LONG_DOUBLE)
        else()
            _arnsf_header_probe(${header} "${probe}" long_double_other_digits FAIL "${_digits}" -DARNSF_PROBE_LONG_DOUBLE)
        endif()
    endif()

    # FLT_EVAL_METHOD != 0 (x87), where the toolchain can produce it.
    if(NOT MSVC)
        set(_x87_flags -m32 -mfpmath=387 -mno-sse)
        set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
        try_compile(_x87_possible "${CMAKE_CURRENT_BINARY_DIR}/${_stem}_config_checks/x87_probe"
            SOURCES "${_arnsf_cfg_dir}/config/eval_method_probe.cpp"
            COMPILE_DEFINITIONS ${_x87_flags}
            CXX_STANDARD 23)
        unset(CMAKE_TRY_COMPILE_TARGET_TYPE)
        if(_x87_possible)
            _arnsf_header_probe(${header} "${probe}" x87_eval_method FAIL "${_eval}" ${_x87_flags})
        elseif(ARNSF_REQUIRE_X87_CHECK)
            message(FATAL_ERROR "${header} configuration check 'x87_eval_method': cannot run, but ARNSF_REQUIRE_X87_CHECK is ON (install a 32-bit toolchain, e.g. g++-multilib)")
        else()
            message(STATUS "${header} configuration check 'x87_eval_method': skipped (this toolchain cannot produce FLT_EVAL_METHOD != 0)")
        endif()
    elseif(ARNSF_REQUIRE_X87_CHECK)
        message(FATAL_ERROR "${header} configuration check 'x87_eval_method': cannot run with MSVC, but ARNSF_REQUIRE_X87_CHECK is ON")
    endif()
endfunction()
