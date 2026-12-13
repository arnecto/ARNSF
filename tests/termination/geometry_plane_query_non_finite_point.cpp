// SPDX-License-Identifier: Apache-2.0
// Plane point queries assert a finite point (TECHNICAL_SPECIFICATION §8.5.5).

#include "termination_common.hpp"

#include <arnsf/geometry/plane.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double large = 1e308;
    const double notFinite = large * 10.0;  // +infinity at run time
    const double result = arnsf::geometry::signedDistance(arnsf::geometry::Planed{}, {notFinite, 0.0, 0.0});
    static_cast<void>(result);
    return arnsf_termination::notTerminated();
#endif
}
