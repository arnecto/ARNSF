// SPDX-License-Identifier: Apache-2.0
// Matrix4::column asserts its precondition i < 4.

#include "termination_common.hpp"

#include <arnsf/math/matrix4.hpp>

#include <cstddef>

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    const arnsf::math::Matrix4d m = arnsf::math::Matrix4d::identity();
    volatile std::size_t index = 4;
    const auto column = m.column(index);
    static_cast<void>(column);
    return arnsf_termination::notTerminated();
#endif
}
