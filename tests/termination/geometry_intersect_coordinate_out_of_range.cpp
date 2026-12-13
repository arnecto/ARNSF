// SPDX-License-Identifier: Apache-2.0
// intersect asserts coordinates of at most B_T (TECHNICAL_SPECIFICATION §8.5.6.3, test B_T-1).

#include "termination_common.hpp"

#include <arnsf/geometry/intersection.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double huge = 1.0e300;
    const auto line = arnsf::geometry::Lined::tryNormalizing({huge, 0.0, 0.0}, {0.0, 0.0, 1.0});
    static_cast<void>(arnsf::geometry::intersect(*line, arnsf::geometry::Planed{}));
    return arnsf_termination::notTerminated();
#endif
}
