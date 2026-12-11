// SPDX-License-Identifier: Apache-2.0
// EXPERIMENTAL (not production). Non-inlined entry points that run FP work in the caller's current
// FP environment (MXCSR). They live in their own translation unit so that no compiler can move
// arithmetic across the environment change made by the test driver, and so that this TU needs no
// `fenv_access` pragma (which was seen to suppress contraction in MSVC, RESULTS.md observation 5).
#pragma once
#include "cert.hpp"
#include "standin.hpp"

namespace cert {

// Evaluate the certificate over caller-supplied B and N (copy producers). vol: S2 (volatile) or not.
// fma: explicit fused residual association instead of the written expression.
Out<float> run_cert(const float* B, const float* N, int e, float maxCond, bool checkExp, bool vol, bool fma);
Out<double> run_cert(const double* B, const double* N, int e, double maxCond, bool checkExp, bool vol, bool fma);

// e = ilogb(max |m|) and B = scalbn(m, -e), elementwise, in the current FP environment.
void prep_scale(const float* m, float* B, int* e);
void prep_scale(const double* m, double* B, int* e);

// scalbn applied in the current FP environment (to observe whether the platform scalbn honours DAZ/FTZ).
float scalbn_probe(float x, int n);
double scalbn_probe(double x, int n);

// Residual norm of the M1 expression with volatile temporaries (no contraction possible).
float ref_m1_rho(const float* B, const float* N);
double ref_m1_rho(const double* B, const double* N);

// Single-stored-N/B behavioural trial with the stand-in producers: runs the full certificate
// with the hook (runAll) and returns the recorded reads. vol selects S2 storage.
void hook_trial(const ProbeIn<float>& in, bool vol, Rec<float>* rec);
void hook_trial(const ProbeIn<double>& in, bool vol, Rec<double>* rec);

// Stand-in N evaluated two explicit ways (fused / unfused with volatile temporaries) in the
// current FP environment, for the negative control.
void standin_fused(const ProbeIn<float>& in, float* out);
void standin_unfused(const ProbeIn<float>& in, float* out);
void standin_fused(const ProbeIn<double>& in, double* out);
void standin_unfused(const ProbeIn<double>& in, double* out);

}  // namespace cert
