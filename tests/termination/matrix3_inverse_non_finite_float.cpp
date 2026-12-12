// SPDX-License-Identifier: Apache-2.0
// inverse(m) for Matrix3f asserts a finite inverse (level 2).

#include "termination_common.hpp"

#include <arnsf/math/matrix3.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile float h = 1e20F;
    volatile float d = 1e-30F;
    const float big = h;
    const float small = d;
    const auto m =
        arnsf::math::Matrix3f::fromColumns({big, big, big}, {small, 0.0F, 0.0F}, {big, 2.0F * big, 3.0F * big});
    const auto inv = arnsf::math::inverse(m);
    static_cast<void>(inv);
    return arnsf_termination::notTerminated();
#endif
}
