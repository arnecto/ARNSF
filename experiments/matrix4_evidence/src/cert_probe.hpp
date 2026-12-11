// SPDX-License-Identifier: Apache-2.0
// EXPERIMENTAL (not production). Out-of-line instantiations of the certificate for generated-code
// inspection (B8). Each probe is a separate non-inlined function with C linkage so that its
// listing and its post-link disassembly can be located by name.
#pragma once
#include "cert.hpp"
#include "standin.hpp"
extern "C" {
int probe_f32_vol(const cert::ProbeIn<float>*, float maxCond, cert::Out<float>*);
int probe_f32_plain(const cert::ProbeIn<float>*, float maxCond, cert::Out<float>*);
int probe_f64_vol(const cert::ProbeIn<double>*, double maxCond, cert::Out<double>*);
int probe_f64_plain(const cert::ProbeIn<double>*, double maxCond, cert::Out<double>*);
}
