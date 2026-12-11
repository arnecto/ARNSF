// SPDX-License-Identifier: Apache-2.0
// quaternionFromEuler asserts a listed EulerOrder (TECHNICAL_SPECIFICATION §8.4.5).

#include "termination_common.hpp"

#include <arnsf/math/euler.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile std::uint8_t raw = 24U;
    const auto order = static_cast<arnsf::math::EulerOrder>(static_cast<std::uint8_t>(raw));
    const auto q = arnsf::math::quaternionFromEuler(order, arnsf::math::EulerAnglesd{0.1, 0.2, 0.3});
    static_cast<void>(q);
    return arnsf_termination::notTerminated();
#endif
}
