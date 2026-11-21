// SPDX-License-Identifier: Apache-2.0
// A failed ARNSF_ASSERT_EXPENSIVE terminates at level 2 (skipped below level 2).

#include "termination_common.hpp"

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    volatile bool condition = false;
    ARNSF_ASSERT_EXPENSIVE(condition);
    return arnsf_termination::notTerminated();
#endif
}
