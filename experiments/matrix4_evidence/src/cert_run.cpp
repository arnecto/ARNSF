// SPDX-License-Identifier: Apache-2.0
// EXPERIMENTAL (not production). See cert_run.hpp.
#include "cert_run.hpp"

#if defined(_MSC_VER)
#define ME_NOINLINE __declspec(noinline)
#else
#define ME_NOINLINE __attribute__((noinline))
#endif

namespace cert {
namespace {

template <class T>
Out<T> run_cert_impl(const T* B, const T* N, int e, T maxCond, bool checkExp, bool vol, bool fma) {
    auto pb = [B](int i) { return B[i]; };
    auto pn = [N](int i) { return N[i]; };
    if (vol) {
        return fma ? evaluate<T, true, false, ResidualMode::Fma>(e, maxCond, checkExp, false, pb, pn, nullptr)
                   : evaluate<T, true, false, ResidualMode::Plain>(e, maxCond, checkExp, false, pb, pn, nullptr);
    }
    return fma ? evaluate<T, false, false, ResidualMode::Fma>(e, maxCond, checkExp, false, pb, pn, nullptr)
               : evaluate<T, false, false, ResidualMode::Plain>(e, maxCond, checkExp, false, pb, pn, nullptr);
}

template <class T>
void prep_scale_impl(const T* m, T* B, int* e) {
    T mx = 0;
    for (int i = 0; i < 16; ++i) {
        const T a = std::fabs(m[i]);
        if (a > mx)
            mx = a;
    }
    *e = std::ilogb(mx);
    for (int i = 0; i < 16; ++i)
        B[i] = std::scalbn(m[i], -*e);
}

template <class T>
T ref_m1_rho_impl(const T* B, const T* N) {
    T rho = 0;
    for (int i = 0; i < 4; ++i) {
        T rowsum = 0;
        for (int j = 0; j < 4; ++j) {
            volatile T p0 = B[4 * i] * N[j];
            volatile T p1 = B[4 * i + 1] * N[4 + j];
            volatile T p2 = B[4 * i + 2] * N[8 + j];
            volatile T p3 = B[4 * i + 3] * N[12 + j];
            volatile T s = p0 + p1;
            s = s + p2;
            s = s + p3;
            s = s - T(i == j ? 1 : 0);
            const T a = std::fabs(static_cast<T>(s));
            rowsum = (j == 0) ? a : rowsum + a;
        }
        if (i == 0)
            rho = rowsum;
        else if (rowsum > rho)
            rho = rowsum;
    }
    return rho;
}

template <class T>
void hook_trial_impl(const ProbeIn<T>& in, bool vol, Rec<T>* rec) {
    rec->clear();
    const int e = in.e;
    if (vol) {
        (void)evaluate<T, true, true, ResidualMode::Plain>(e, std::numeric_limits<T>::max(), true, true,
                                                           StandInB<T>{&in}, StandInN<T>{&in}, rec);
    } else {
        (void)evaluate<T, false, true, ResidualMode::Plain>(e, std::numeric_limits<T>::max(), true, true,
                                                            StandInB<T>{&in}, StandInN<T>{&in}, rec);
    }
}

template <class T>
void fused_impl(const ProbeIn<T>& in, T* out) {
    for (int i = 0; i < 16; ++i)
        out[i] = std::fma(in.a[i], in.b[i], in.c[i] * in.e2[i]) / in.d;
}
template <class T>
void unfused_impl(const ProbeIn<T>& in, T* out) {
    for (int i = 0; i < 16; ++i) {
        volatile T p = in.a[i] * in.b[i];
        volatile T q = in.c[i] * in.e2[i];
        volatile T s = p + q;
        out[i] = static_cast<T>(s) / in.d;
    }
}

}  // namespace

ME_NOINLINE Out<float> run_cert(const float* B, const float* N, int e, float c, bool ce, bool v, bool f) {
    return run_cert_impl<float>(B, N, e, c, ce, v, f);
}
ME_NOINLINE Out<double> run_cert(const double* B, const double* N, int e, double c, bool ce, bool v, bool f) {
    return run_cert_impl<double>(B, N, e, c, ce, v, f);
}
ME_NOINLINE void prep_scale(const float* m, float* B, int* e) {
    prep_scale_impl<float>(m, B, e);
}
ME_NOINLINE void prep_scale(const double* m, double* B, int* e) {
    prep_scale_impl<double>(m, B, e);
}
ME_NOINLINE float scalbn_probe(float x, int n) {
    return std::scalbn(x, n);
}
ME_NOINLINE double scalbn_probe(double x, int n) {
    return std::scalbn(x, n);
}
ME_NOINLINE float ref_m1_rho(const float* B, const float* N) {
    return ref_m1_rho_impl<float>(B, N);
}
ME_NOINLINE double ref_m1_rho(const double* B, const double* N) {
    return ref_m1_rho_impl<double>(B, N);
}
ME_NOINLINE void hook_trial(const ProbeIn<float>& in, bool v, Rec<float>* r) {
    hook_trial_impl<float>(in, v, r);
}
ME_NOINLINE void hook_trial(const ProbeIn<double>& in, bool v, Rec<double>* r) {
    hook_trial_impl<double>(in, v, r);
}
ME_NOINLINE void standin_fused(const ProbeIn<float>& in, float* o) {
    fused_impl<float>(in, o);
}
ME_NOINLINE void standin_unfused(const ProbeIn<float>& in, float* o) {
    unfused_impl<float>(in, o);
}
ME_NOINLINE void standin_fused(const ProbeIn<double>& in, double* o) {
    fused_impl<double>(in, o);
}
ME_NOINLINE void standin_unfused(const ProbeIn<double>& in, double* o) {
    unfused_impl<double>(in, o);
}

}  // namespace cert
