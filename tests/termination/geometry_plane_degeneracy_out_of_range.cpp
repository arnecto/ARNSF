// SPDX-License-Identifier: Apache-2.0
// A degeneracy tolerance above 1 is rejected (TECHNICAL_SPECIFICATION §8.5.6.2).

#include "termination_common.hpp"

#include <arnsf/geometry/plane.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double degeneracy = 2.0;
    const auto result = arnsf::geometry::Planed::tryFromPoints({}, {1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, degeneracy);
    static_cast<void>(result);
    return arnsf_termination::notTerminated();
#endif
}
