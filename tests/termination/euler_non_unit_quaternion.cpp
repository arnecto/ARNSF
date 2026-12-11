// SPDX-License-Identifier: Apache-2.0
// eulerFromQuaternion asserts isUnit(q) (TECHNICAL_SPECIFICATION §8.4.5).

#include "termination_common.hpp"

#include <arnsf/math/euler.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double scale = 2.0;
    const auto q = arnsf::math::Quaterniond::fromXYZW(0.0, 0.0, 0.0, scale);
    const auto e = arnsf::math::eulerFromQuaternion(arnsf::math::EulerOrder::ExtrinsicZYX, q);
    static_cast<void>(e);
    return arnsf_termination::notTerminated();
#endif
}
