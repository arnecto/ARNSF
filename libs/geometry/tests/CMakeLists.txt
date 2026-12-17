# SPDX-License-Identifier: Apache-2.0
#
# arnsf::geometry tests (TECHNICAL_SPECIFICATION §8.5.7).

include(ArnsfTesting)

arnsf_add_catch_test(arnsf_geometry_tests
    SOURCES
        test_closest_points.cpp
        test_intersect_plane.cpp
        test_intersect_triangle.cpp
        test_plane.cpp
        test_point_queries.cpp
        test_primitives.cpp
        test_rigid_motion.cpp
        test_scalbn_subnormal.cpp
        test_transformed.cpp
        test_triangle_normal.cpp
        test_triangle_queries.cpp
    LINK arnsf::geometry
    LABELS geometry)
# test_plane.cpp reads the private factor of Plane through the private header (§8.5.5).
target_include_directories(arnsf_geometry_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../src")

# Test FP2 (§8.5.7; ADR-031): the compiled geometry sources and their tests built with FMA
# contraction, an exception for tests only to the contraction-off rule of §10.9. The production
# library is unchanged. GCC and Clang on x86-64; running it needs a CPU with FMA. The tests that
# require bit-identical results (K1, K2, PF-1, PS-6) are left out of this build (owner decision,
# 2026-12-13); probes in test_plane.cpp and test_triangle_normal.cpp fail if the flags produce no
# fused operation. Not built with ARNSF_SANITIZERS: the instrumentation keeps Clang from fusing the
# plane queries, and the same sources are sanitized in arnsf_geometry_tests.
if(NOT MSVC AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$" AND ARNSF_SANITIZERS STREQUAL "")
    set(_arnsf_fp2_flags -O2 -ffp-contract=fast -mfma)

    add_library(arnsf_geometry_contraction STATIC
        ../src/closest_points.cpp ../src/fp_model.cpp ../src/intersect_plane.cpp ../src/intersect_triangle.cpp ../src/plane.cpp
        ../src/triangle.cpp)
    target_include_directories(arnsf_geometry_contraction
        PUBLIC ../include
        PRIVATE ../src)
    target_compile_features(arnsf_geometry_contraction PUBLIC cxx_std_23)
    target_link_libraries(arnsf_geometry_contraction PUBLIC arnsf::math arnsf::core)
    arnsf_apply_build_flags(arnsf_geometry_contraction)
    target_compile_options(arnsf_geometry_contraction PRIVATE ${_arnsf_fp2_flags})

    arnsf_add_catch_test(arnsf_geometry_contraction_tests
        SOURCES test_closest_points.cpp test_intersect_plane.cpp test_intersect_triangle.cpp test_plane.cpp test_rigid_motion.cpp
            test_triangle_normal.cpp test_triangle_queries.cpp
        LINK arnsf_geometry_contraction
        LABELS geometry)
    target_include_directories(arnsf_geometry_contraction_tests PRIVATE ../src)
    target_compile_definitions(arnsf_geometry_contraction_tests PRIVATE ARNSF_TEST_CONTRACTION_EFFECTIVE)
    target_compile_options(arnsf_geometry_contraction_tests PRIVATE ${_arnsf_fp2_flags})
endif()

# Configure-time compile tests of the floating-point model guards (§8.5.6.1, test FP1). No
# `long double` case: the guard header declares no scalar template.
include("${PROJECT_SOURCE_DIR}/libs/math/tests/HeaderConfigChecks.cmake")
arnsf_header_config_checks(geometry fp_model.hpp
    "${CMAKE_CURRENT_LIST_DIR}/config/fp_model_config_probe.cpp" NO_LONG_DOUBLE)

# Configure-time compile tests of the scalar-type rule (§8.5.2, ADR-031): every primitive and
# the closest-point result type compile with `double` and are rejected with `long double`, also where it has 53 digits.
foreach(_arnsf_primitive IN ITEMS Line Ray Segment Plane Triangle Sphere Box Capsule PointOnLine
        Barycentric TriangleClosestPoint ParametricPoint IntersectionTolerances TriangleHit
        CoplanarIntersection ClosestPointPair)
    set(_arnsf_probe "${CMAKE_CURRENT_LIST_DIR}/config/scalar_type_probe.cpp")
    _arnsf_header_probe(geometry/scalar.hpp "${_arnsf_probe}" ${_arnsf_primitive}_double PASS ""
        -DARNSF_PROBE_PRIMITIVE=${_arnsf_primitive})
    _arnsf_header_probe(geometry/scalar.hpp "${_arnsf_probe}" ${_arnsf_primitive}_long_double FAIL
        "arnsf::geometry supports float and double only"
        -DARNSF_PROBE_PRIMITIVE=${_arnsf_primitive} -DARNSF_PROBE_UNSUPPORTED_SCALAR)
endforeach()
