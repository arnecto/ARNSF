# SPDX-License-Identifier: Apache-2.0
#
# arnsf::geometry tests (TECHNICAL_SPECIFICATION §8.5.7).

include(ArnsfTesting)

arnsf_add_catch_test(arnsf_geometry_tests
    SOURCES
        test_point_queries.cpp
        test_primitives.cpp
        test_transformed.cpp
    LINK arnsf::geometry
    LABELS geometry)

# Configure-time compile tests of the floating-point model guards (§8.5.6.1, test FP1). No
# `long double` case: the guard header declares no scalar template.
include("${PROJECT_SOURCE_DIR}/libs/math/tests/HeaderConfigChecks.cmake")
arnsf_header_config_checks(geometry fp_model.hpp
    "${CMAKE_CURRENT_LIST_DIR}/config/fp_model_config_probe.cpp" NO_LONG_DOUBLE)

# Configure-time compile tests of the scalar-type rule (§8.5.2, ADR-031): every primitive and
# the closest-point result type compile with `double` and are rejected with `long double`, also where it has 53 digits.
foreach(_arnsf_primitive IN ITEMS Line Ray Segment Triangle Sphere Box Capsule PointOnLine)
    set(_arnsf_probe "${CMAKE_CURRENT_LIST_DIR}/config/scalar_type_probe.cpp")
    _arnsf_header_probe(geometry/scalar.hpp "${_arnsf_probe}" ${_arnsf_primitive}_double PASS ""
        -DARNSF_PROBE_PRIMITIVE=${_arnsf_primitive})
    _arnsf_header_probe(geometry/scalar.hpp "${_arnsf_probe}" ${_arnsf_primitive}_long_double FAIL
        "arnsf::geometry supports float and double only"
        -DARNSF_PROBE_PRIMITIVE=${_arnsf_primitive} -DARNSF_PROBE_UNSUPPORTED_SCALAR)
endforeach()
