# SPDX-License-Identifier: Apache-2.0
#
# arnsf::geometry tests (TECHNICAL_SPECIFICATION §8.5.7).

# Configure-time compile tests of the floating-point model guards (§8.5.6.1, test FP1). No
# `long double` case: the guard header declares no scalar template.
include("${PROJECT_SOURCE_DIR}/libs/math/tests/HeaderConfigChecks.cmake")
arnsf_header_config_checks(geometry fp_model.hpp
    "${CMAKE_CURRENT_LIST_DIR}/config/fp_model_config_probe.cpp" NO_LONG_DOUBLE)
