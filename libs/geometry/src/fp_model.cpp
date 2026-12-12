// SPDX-License-Identifier: Apache-2.0

#include <arnsf/geometry/fp_model.hpp>

namespace arnsf::geometry::detail {

int compiledFltEvalMethod() noexcept {
    return FLT_EVAL_METHOD;
}

}  // namespace arnsf::geometry::detail
