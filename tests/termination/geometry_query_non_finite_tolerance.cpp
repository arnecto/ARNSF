// SPDX-License-Identifier: Apache-2.0
// contains asserts a finite tolerance (TECHNICAL_SPECIFICATION §8.5.5, §8.5.6.0).

#include "termination_common.hpp"

#include <arnsf/geometry/sphere.hpp>

#include <limits>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double bad = std::numeric_limits<double>::quiet_NaN();
    const auto result = arnsf::geometry::contains(arnsf::geometry::Sphered{}, arnsf::math::Vector3d{}, bad);
    static_cast<void>(result);
    return arnsf_termination::notTerminated();
#endif
}
