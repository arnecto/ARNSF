// SPDX-License-Identifier: Apache-2.0
// transformed asserts a valid (finite) primitive (TECHNICAL_SPECIFICATION §8.5.5.6).

#include "termination_common.hpp"

#include <arnsf/geometry/triangle.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double large = 1e308;
    const double notFinite = large * 10.0;  // +infinity at run time
    const arnsf::geometry::Triangled triangle{{}, {notFinite, 0.0, 0.0}, {}};
    const auto result = arnsf::geometry::transformed(arnsf::math::Transformd{}, triangle);
    static_cast<void>(result);
    return arnsf_termination::notTerminated();
#endif
}
