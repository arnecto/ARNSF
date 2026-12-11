// SPDX-License-Identifier: Apache-2.0
// normalize(v) for Vector2 asserts its precondition: v finite and non-zero.

#include "termination_common.hpp"

#include <arnsf/math/vector2.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double zero = 0.0;
    const arnsf::math::Vector2d v{zero, zero};
    const auto n = arnsf::math::normalize(v);
    static_cast<void>(n);
    return arnsf_termination::notTerminated();
#endif
}
