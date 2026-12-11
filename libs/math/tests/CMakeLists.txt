# SPDX-License-Identifier: Apache-2.0
#
# arnsf::math tests (TECHNICAL_SPECIFICATION §8.2, §8.4; ROADMAP M0-AC-16, M0-AC-17).

include(ArnsfTesting)

arnsf_add_catch_test(arnsf_math_tests
    SOURCES
        test_conventions.cpp
        test_euler.cpp
        test_matrix3.cpp
        test_quaternion.cpp
        test_scalar.cpp
        test_transform.cpp
        test_vector2.cpp
        test_vector3.cpp
        test_vector4.cpp
    LINK arnsf::math
    LABELS math)

# Configure-time compile tests of the euler.hpp configuration checks (§8.4.7).
include("${CMAKE_CURRENT_LIST_DIR}/EulerConfigChecks.cmake")
