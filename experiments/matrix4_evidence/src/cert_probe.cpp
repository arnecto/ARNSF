// SPDX-License-Identifier: Apache-2.0
// EXPERIMENTAL (not production). See cert_probe.hpp.
#include "cert_probe.hpp"

#if defined(_MSC_VER)
#define ME_NOINLINE __declspec(noinline)
#else
#define ME_NOINLINE __attribute__((noinline))
#endif

namespace {
template <class T, bool Vol>
int run(const cert::ProbeIn<T>* in, T maxCond, cert::Out<T>* out) {
    // Production behaviour: no hook, early exit on every rejection, exponent check on.
    *out = cert::evaluate<T, Vol, false, cert::ResidualMode::Plain>(in->e, maxCond, true, false, cert::StandInB<T>{in},
                                                                    cert::StandInN<T>{in}, nullptr);
    return static_cast<int>(out->status);
}
}  // namespace

extern "C" {
ME_NOINLINE int probe_f32_vol(const cert::ProbeIn<float>* i, float c, cert::Out<float>* o) {
    return run<float, true>(i, c, o);
}
ME_NOINLINE int probe_f32_plain(const cert::ProbeIn<float>* i, float c, cert::Out<float>* o) {
    return run<float, false>(i, c, o);
}
ME_NOINLINE int probe_f64_vol(const cert::ProbeIn<double>* i, double c, cert::Out<double>* o) {
    return run<double, true>(i, c, o);
}
ME_NOINLINE int probe_f64_plain(const cert::ProbeIn<double>* i, double c, cert::Out<double>* o) {
    return run<double, false>(i, c, o);
}
}
