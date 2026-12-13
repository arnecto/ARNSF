# SPDX-License-Identifier: Apache-2.0
#
# Compiler flags for ARNSF's own targets (TECHNICAL_SPECIFICATION §10.9, §11.5).
# Flags are applied PRIVATE to ARNSF targets only; consumers keep their own flags.

# Applies warnings, floating-point and exception settings to one ARNSF target.
function(arnsf_apply_build_flags target)
    if(MSVC)
        target_compile_options(${target} PRIVATE
            /W4 /permissive- /Zc:__cplusplus /utf-8 /EHsc /fp:precise)
        if(ARNSF_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
        if(ARNSF_ENABLE_NATIVE_ARCH)
            target_compile_options(${target} PRIVATE /arch:AVX2)
        endif()
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
            -Wnon-virtual-dtor -Wold-style-cast -Woverloaded-virtual
            -Wnull-dereference -Wdouble-promotion -Wimplicit-fallthrough
            -ffp-contract=off
            # Override consumer flags that permit reassociation without defining a fast-math
            # macro (FA2, §8.5.6.1); they come after CMAKE_CXX_FLAGS on the command line.
            -fno-associative-math -fno-reciprocal-math -fsigned-zeros)
        # GCC only: without it GCC, given -funsafe-math-optimizations, still factors a halved
        # difference in DEG (§10.9). Clang does not need it, and with it stops contracting, which
        # the contraction test builds rely on.
        if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            target_compile_options(${target} PRIVATE -ftrapping-math)
        endif()
        if(ARNSF_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
        if(ARNSF_DISABLE_EXCEPTIONS)
            target_compile_options(${target} PRIVATE -fno-exceptions)
        endif()
        if(ARNSF_ENABLE_NATIVE_ARCH)
            target_compile_options(${target} PRIVATE -march=native)
        endif()
    endif()
endfunction()

# Adds sanitizer flags to every target defined after this call (GCC/Clang only).
macro(arnsf_apply_global_sanitizers)
    if(NOT ARNSF_SANITIZERS STREQUAL "")
        if(MSVC)
            message(FATAL_ERROR "ARNSF_SANITIZERS is supported only with GCC and Clang")
        endif()
        string(REPLACE ";" "," _arnsf_sanitizers "${ARNSF_SANITIZERS}")
        add_compile_options(-fsanitize=${_arnsf_sanitizers} -fno-sanitize-recover=all
                            -fno-omit-frame-pointer -O1 -g)
        add_link_options(-fsanitize=${_arnsf_sanitizers})
        unset(_arnsf_sanitizers)
    endif()
endmacro()
