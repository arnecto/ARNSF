// SPDX-License-Identifier: Apache-2.0
//
// Configure-time probe for <arnsf/geometry/fp_model.hpp> (TECHNICAL_SPECIFICATION §8.5.6.1,
// test FP1). It is compiled, never linked or run, by try_compile in HeaderConfigChecks.cmake:
// once as a control with default compiler flags, and then with flags under which the header
// must fail to compile with its own diagnostic.

#include <arnsf/geometry/fp_model.hpp>

int arnsfGeometryFpModelConfigProbe() {
    return arnsf::geometry::detail::compiledFltEvalMethod();
}
