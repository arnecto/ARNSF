// SPDX-License-Identifier: Apache-2.0
// Matrix4::fromTransform asserts isUnit(rotation) at the expensive level (inherited from toRotationMatrix).

#include "termination_common.hpp"

#include <arnsf/math/matrix4.hpp>

#include <cstddef>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double scale = 2.0;
    const arnsf::math::Transformd t{arnsf::math::Quaterniond::fromXYZW(0.0, 0.0, 0.0, scale), arnsf::math::Vector3d{}};
    const auto m = arnsf::math::Matrix4d::fromTransform(t);
    static_cast<void>(m);
    return arnsf_termination::notTerminated();
#endif
}
