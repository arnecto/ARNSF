// SPDX-License-Identifier: Apache-2.0
// transformed asserts point coordinates within B_T (TECHNICAL_SPECIFICATION §8.5.5.6).

#include "termination_common.hpp"

#include <arnsf/geometry/sphere.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile float huge = 1e35F;
    const auto sphere = arnsf::geometry::Spheref::tryFromCenterRadius({huge, 0.0F, 0.0F}, 1.0F);
    if (!sphere) {
        return 0;  // exit code 0 => the WILL_FAIL test fails
    }
    const auto result = arnsf::geometry::transformed(arnsf::math::Transformf{}, *sphere);
    static_cast<void>(result);
    return arnsf_termination::notTerminated();
#endif
}
