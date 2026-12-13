// SPDX-License-Identifier: Apache-2.0
// intersect asserts triangle coordinates of at most B_T (TECHNICAL_SPECIFICATION §8.5.6.3).

#include "termination_common.hpp"

#include <arnsf/geometry/intersection.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double huge = 1.0e300;
    const arnsf::geometry::Triangled triangle{{huge, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}};
    static_cast<void>(arnsf::geometry::intersect(arnsf::geometry::Rayd{}, triangle));
    return arnsf_termination::notTerminated();
#endif
}
