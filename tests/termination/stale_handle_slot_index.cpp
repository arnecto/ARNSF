// SPDX-License-Identifier: Apache-2.0
// HandleTable::slotIndex asserts its precondition isValid(handle) (§4.2 accessor policy).

#include "termination_common.hpp"

#include <arnsf/core/handle_table.hpp>

namespace {
struct Tag {};
}  // namespace

int main() {
#if ARNSF_ASSERT_LEVEL < ARNSF_TERMINATION_MIN_LEVEL
    return arnsf_termination::kSkipped;
#else
    arnsf_termination::prepare(true);
    arnsf::core::HandleTable<Tag> table;
    const auto handle = table.allocate();
    if (!handle.has_value() || !table.release(*handle).has_value()) {
        std::fprintf(stderr, "ARNSF-TERMINATION-FAILURE: setup failed\n");
        return 0;  // exit code 0 => the WILL_FAIL test fails
    }
    const auto index = table.slotIndex(*handle);  // stale handle
    static_cast<void>(index);
    return arnsf_termination::notTerminated();
#endif
}
