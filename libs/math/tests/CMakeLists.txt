# SPDX-License-Identifier: Apache-2.0
#
# arnsf::math tests (TECHNICAL_SPECIFICATION §8.2, §8.4; ROADMAP M0-AC-16, M0-AC-17).

include(ArnsfTesting)

arnsf_add_catch_test(arnsf_math_tests
    SOURCES
        test_conventions.cpp
        test_euler.cpp
        test_matrix3.cpp
        test_matrix3_inverse.cpp
        test_matrix4.cpp
        test_matrix4_inverse.cpp
        test_quaternion.cpp
        test_scalar.cpp
        test_transform.cpp
        test_vector2.cpp
        test_vector3.cpp
        test_vector4.cpp
    LINK arnsf::math
    LABELS math)

# Configure-time compile tests of the floating-point configuration checks of euler.hpp and
# matrix4.hpp (§8.4.7).
include("${CMAKE_CURRENT_LIST_DIR}/HeaderConfigChecks.cmake")
arnsf_header_config_checks(math euler.hpp "${CMAKE_CURRENT_LIST_DIR}/config/euler_config_probe.cpp")
arnsf_header_config_checks(math matrix4.hpp "${CMAKE_CURRENT_LIST_DIR}/config/matrix4_config_probe.cpp")

# Contraction-effective build of the Matrix3 and Matrix4 inversion tests (§8.4.7, ADR-037 item 9):
# an exception, for tests only, to the contraction-off rule of §10.9 (ROADMAP M0-AC-07). The
# fusion probe in test_matrix4_fusion.cpp fails if the flags produce no fusion. The options added
# here come after ARNSF's own and override them. Running it needs a CPU with FMA (and AVX2 on
# MSVC).
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    set(_arnsf_contraction arnsf_math_contraction_tests)
    add_executable(${_arnsf_contraction} test_matrix3_inverse.cpp test_matrix4_inverse.cpp test_matrix4_fusion.cpp)
    target_link_libraries(${_arnsf_contraction} PRIVATE arnsf_test_main arnsf::math)
    target_compile_definitions(${_arnsf_contraction} PRIVATE ARNSF_TEST_CONTRACTION_EFFECTIVE)
    arnsf_apply_build_flags(${_arnsf_contraction})
    if(MSVC)
        # Fusion needs optimization, which /RTC1 of the Debug configuration forbids: the test is
        # registered for the optimized configurations only.
        target_compile_options(${_arnsf_contraction} PRIVATE /fp:contract /arch:AVX2)
        add_test(NAME ${_arnsf_contraction} COMMAND ${_arnsf_contraction}
                 CONFIGURATIONS Release RelWithDebInfo MinSizeRel)
    else()
        target_compile_options(${_arnsf_contraction} PRIVATE -O2 -ffp-contract=fast -mfma)
        add_test(NAME ${_arnsf_contraction} COMMAND ${_arnsf_contraction})
    endif()
    if(TEST ${_arnsf_contraction})
        set_tests_properties(${_arnsf_contraction} PROPERTIES TIMEOUT 300 LABELS math)
    endif()
endif()
