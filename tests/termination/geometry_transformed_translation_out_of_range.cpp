// SPDX-License-Identifier: Apache-2.0
// transformed asserts translation components within B_T (TECHNICAL_SPECIFICATION §8.5.5.6).

#include "termination_common.hpp"

#include <arnsf/geometry/line.hpp>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double huge = 1e300;
    const arnsf::math::Transformd t{arnsf::math::Quaterniond::identity(), arnsf::math::Vector3d{0.0, huge, 0.0}};
    const auto result = arnsf::geometry::transformed(t, arnsf::geometry::Lined{});
    static_cast<void>(result);
    return arnsf_termination::notTerminated();
#endif
}
