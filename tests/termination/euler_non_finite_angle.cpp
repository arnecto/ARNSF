// SPDX-License-Identifier: Apache-2.0
// quaternionFromEuler asserts finite angles (TECHNICAL_SPECIFICATION §8.4.5).

#include "termination_common.hpp"

#include <arnsf/math/euler.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double inf = 1.0e308;
    const double notFinite = inf * 10.0;  // +infinity at run time
    const auto q = arnsf::math::quaternionFromEuler(arnsf::math::EulerOrder::IntrinsicXYZ,
                                                     arnsf::math::EulerAnglesd{0.0, notFinite, 0.0});
    static_cast<void>(q);
    return arnsf_termination::notTerminated();
#endif
}
