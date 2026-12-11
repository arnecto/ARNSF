// SPDX-License-Identifier: Apache-2.0
// Compiles iff the compiler evaluates floating-point expressions with excess precision
// (FLT_EVAL_METHOD != 0), as with x87 code generation on 32-bit x86.

#include <cfloat>

static_assert(FLT_EVAL_METHOD != 0);

int arnsfEvalMethodProbe() {
    return 0;
}
