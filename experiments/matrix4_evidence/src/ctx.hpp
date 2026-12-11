// SPDX-License-Identifier: Apache-2.0
// The same source expression compiled in two translation-unit contexts (experimental harness).
#pragma once
float ctx_a_expr(float a, float b, float c, float e, float d);  // ctx_a.cpp: plain context
float ctx_b_expr(float a, float b, float c, float e, float d);  // ctx_b.cpp: after a fenv_access pragma pair (MSVC)
