// SPDX-License-Identifier: Apache-2.0
// A segment query asserts a finite segment (TECHNICAL_SPECIFICATION §8.5.4, §8.5.5).

#include "termination_common.hpp"

#include <arnsf/geometry/segment.hpp>

#include <limits>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile double bad = std::numeric_limits<double>::infinity();
    const arnsf::geometry::Segmentd segment{{}, arnsf::math::Vector3d{bad, 0.0, 0.0}};
    const auto result = arnsf::geometry::distance(segment, arnsf::math::Vector3d{});
    static_cast<void>(result);
    return arnsf_termination::notTerminated();
#endif
}
