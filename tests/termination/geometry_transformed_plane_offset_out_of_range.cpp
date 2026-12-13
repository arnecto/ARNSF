// SPDX-License-Identifier: Apache-2.0
// transformed asserts a plane offset of at most B_T (TECHNICAL_SPECIFICATION §8.5.5.6).

#include "termination_common.hpp"

#include <arnsf/geometry/plane.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double offset = 1e300;
    const auto plane = arnsf::geometry::Planed::tryFromNormalDistance({0.0, 0.0, 1.0}, offset);
    if (plane) {
        const auto result = arnsf::geometry::transformed(arnsf::math::Transformd{}, *plane);
        static_cast<void>(result);
    }
    return arnsf_termination::notTerminated();
#endif
}
