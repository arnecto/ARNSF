// SPDX-License-Identifier: Apache-2.0
// A segment-pair query asserts finite segments (TECHNICAL_SPECIFICATION §8.5.4, §8.5.5.2).

#include "termination_common.hpp"

#include <arnsf/geometry/closest_points.hpp>

#include <limits>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double bad = std::numeric_limits<double>::infinity();
    const arnsf::geometry::Segmentd first{{}, arnsf::math::Vector3d{1.0, 0.0, 0.0}};
    const arnsf::geometry::Segmentd second{{}, arnsf::math::Vector3d{bad, 0.0, 0.0}};
    const auto result = arnsf::geometry::distance(first, second);
    static_cast<void>(result);
    return arnsf_termination::notTerminated();
#endif
}
