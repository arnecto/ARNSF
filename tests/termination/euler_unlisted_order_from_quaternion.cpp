// SPDX-License-Identifier: Apache-2.0
// eulerFromQuaternion asserts a listed EulerOrder (TECHNICAL_SPECIFICATION §8.4.5).

#include "termination_common.hpp"

#include <arnsf/math/euler.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile std::uint8_t raw = 200U;
    const auto order = static_cast<arnsf::math::EulerOrder>(static_cast<std::uint8_t>(raw));
    const auto e = arnsf::math::eulerFromQuaternion(order, arnsf::math::Quaterniond::identity());
    static_cast<void>(e);
    return arnsf_termination::notTerminated();
#endif
}
