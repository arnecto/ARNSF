// SPDX-License-Identifier: Apache-2.0
// intersect asserts an angular tolerance of at most 1/2 (TECHNICAL_SPECIFICATION §8.5.6.2, test PC-6).

#include "termination_common.hpp"

#include <arnsf/geometry/intersection.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double angular = 0.6;
    static_cast<void>(arnsf::geometry::intersect(arnsf::geometry::Planed{}, arnsf::geometry::Planed{},
                                                 arnsf::geometry::IntersectionTolerancesd{angular, 0.0, 0.0}));
    return arnsf_termination::notTerminated();
#endif
}
