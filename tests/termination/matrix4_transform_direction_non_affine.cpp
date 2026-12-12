// SPDX-License-Identifier: Apache-2.0
// transformDirection asserts its precondition isAffine(m) (TECHNICAL_SPECIFICATION §8.4.4).

#include "termination_common.hpp"

#include <arnsf/math/matrix4.hpp>

#include <cstddef>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    arnsf::math::Matrix4d m = arnsf::math::Matrix4d::identity();
    volatile double lastRow = 0.5;
    m(3, 1) = lastRow;
    const auto v = arnsf::math::transformDirection(m, arnsf::math::Vector3d{1.0, 2.0, 3.0});
    static_cast<void>(v);
    return arnsf_termination::notTerminated();
#endif
}
