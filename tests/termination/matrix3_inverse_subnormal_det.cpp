// SPDX-License-Identifier: Apache-2.0
// inverse(m) for Matrix3 asserts a normal determinant.

#include "termination_common.hpp"

#include <arnsf/math/matrix3.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double s = 1.4e-108;  // s^3 is subnormal.
    const auto inv = arnsf::math::inverse(arnsf::math::Matrix3d::diagonal({s, s, s}));
    static_cast<void>(inv);
    return arnsf_termination::notTerminated();
#endif
}
