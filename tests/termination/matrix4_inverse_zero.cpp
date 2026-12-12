// SPDX-License-Identifier: Apache-2.0
// inverse(m) for Matrix4 asserts that the procedure accepts m: the zero matrix (§8.4.4).

#include "termination_common.hpp"

#include <arnsf/math/matrix4.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double zero = 0.0;
    const auto m = arnsf::math::Matrix4d::identity() * static_cast<double>(zero);
    const auto inv = arnsf::math::inverse(m);
    static_cast<void>(inv);
    return arnsf_termination::notTerminated();
#endif
}
