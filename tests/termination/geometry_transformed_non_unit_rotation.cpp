// SPDX-License-Identifier: Apache-2.0
// transformed asserts isUnit of the transform rotation (TECHNICAL_SPECIFICATION §8.5.5.6).

#include "termination_common.hpp"

#include <arnsf/geometry/sphere.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double scale = 2.0;
    const arnsf::math::Transformd t{arnsf::math::Quaterniond::fromXYZW(0.0, 0.0, 0.0, scale), arnsf::math::Vector3d{}};
    const auto result = arnsf::geometry::transformed(t, arnsf::geometry::Sphered{});
    static_cast<void>(result);
    return arnsf_termination::notTerminated();
#endif
}
