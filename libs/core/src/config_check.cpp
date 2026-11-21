// SPDX-License-Identifier: Apache-2.0

#include <arnsf/core/config.hpp>

// The one definition of the link-time check symbol (TECHNICAL_SPECIFICATION §11.3).
extern "C" const int ARNSF_DETAIL_CONFIG_CHECK_SYMBOL = 0;

namespace arnsf::core::detail {

int compiledAssertLevel() noexcept {
    return ARNSF_ASSERT_LEVEL;
}

int compiledProfiling() noexcept {
    return ARNSF_ENABLE_PROFILING;
}

}  // namespace arnsf::core::detail
