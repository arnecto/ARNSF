// SPDX-License-Identifier: Apache-2.0
//
// EXPERIMENTAL, NON-NORMATIVE EVIDENCE HARNESS (not production code).
// No Matrix4 type, no inverse algorithm, no public API. This header evaluates only
// the residual nonsingularity certificate of docs/TECHNICAL_SPECIFICATION.md 8.4.4
// (draft sequence steps 4, 11-15, 16-21, with step 5 and step 10 replaced by
// caller-supplied producers of the stored B and N) over caller-supplied data.
#pragma once

#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <type_traits>

// Optional: force the certificate body (with its producers) to be inlined into the caller, to
// inspect the code a consumer gets when the compiler does inline it (probe configurations only).
#if defined(CERT_FORCE_INLINE) && defined(_MSC_VER)
#define CERT_INLINE __forceinline
#elif defined(CERT_FORCE_INLINE)
#define CERT_INLINE __attribute__((always_inline)) inline
#else
#define CERT_INLINE
#endif

namespace cert {

enum class Status {
    Accept = 0,
    RejExponent,         // step 4
    RejNonFiniteN,       // step 11 (old 10)
    RejKappaNonFinite,   // step 14, finite part
    RejMaxCond,          // step 14
    RejGuard,            // step 15
    RejResidual,         // step 18 (written so that NaN rejects)
    RejRescaleNonFinite  // step 20
};

inline const char* name(Status s) {
    switch (s) {
    case Status::Accept: return "Accept";
    case Status::RejExponent: return "RejExponent";
    case Status::RejNonFiniteN: return "RejNonFiniteN";
    case Status::RejKappaNonFinite: return "RejKappaNonFinite";
    case Status::RejMaxCond: return "RejMaxCond";
    case Status::RejGuard: return "RejGuard";
    case Status::RejResidual: return "RejResidual";
    case Status::RejRescaleNonFinite: return "RejRescaleNonFinite";
    }
    return "?";
}

// Residual evaluation form. Plain = the written M1 expression (the compiler may contract it,
// which M2 allows). Fma = one explicit fused association (also inside M2).
enum class ResidualMode { Plain, Fma };

template <class T>
struct Traits;
template <>
struct Traits<float> {
    using U = std::uint32_t;
    static constexpr int e_lo = -103, e_hi = 119, p = 24, emin = -126;
};
template <>
struct Traits<double> {
    using U = std::uint64_t;
    static constexpr int e_lo = -970, e_hi = 1015, p = 53, emin = -1022;
};

// Test-only hook: records the bit pattern each consumer read for each element.
// Consumers of N: 0 finite test, 1 norm, 2 residual, 3 rescale. Consumers of B: 0 norm, 1 residual.
template <class T>
struct Rec {
    using U = typename Traits<T>::U;
    static constexpr int kN = 4, kB = 2;
    U n[kN][16], b[kB][16], prodN[16], prodB[16];
    bool nSeen[kN][16], bSeen[kB][16];
    bool intraMismatch;  // a consumer read two different patterns for one element
    void clear() {
        for (auto& r : n)
            for (auto& x : r)
                x = 0;
        for (auto& r : b)
            for (auto& x : r)
                x = 0;
        for (auto& r : nSeen)
            for (auto& x : r)
                x = false;
        for (auto& r : bSeen)
            for (auto& x : r)
                x = false;
        for (auto& x : prodN)
            x = 0;
        for (auto& x : prodB)
            x = 0;
        intraMismatch = false;
    }
    void noteN(int c, int i, T v) {
        const U x = std::bit_cast<U>(v);
        if (nSeen[c][i]) {
            if (n[c][i] != x)
                intraMismatch = true;
        } else {
            nSeen[c][i] = true;
            n[c][i] = x;
        }
    }
    void noteB(int c, int i, T v) {
        const U x = std::bit_cast<U>(v);
        if (bSeen[c][i]) {
            if (b[c][i] != x)
                intraMismatch = true;
        } else {
            bSeen[c][i] = true;
            b[c][i] = x;
        }
    }
    // Number of (consumer, element) pairs whose pattern differs from what the producer stored.
    int mismatches() const {
        int k = intraMismatch ? 1 : 0;
        for (int c = 0; c < kN; ++c)
            for (int i = 0; i < 16; ++i)
                if (nSeen[c][i] && n[c][i] != prodN[i])
                    ++k;
        for (int c = 0; c < kB; ++c)
            for (int i = 0; i < 16; ++i)
                if (bSeen[c][i] && b[c][i] != prodB[i])
                    ++k;
        return k;
    }
    int reads() const {
        int k = 0;
        for (int c = 0; c < kN; ++c)
            for (int i = 0; i < 16; ++i)
                k += nSeen[c][i];
        for (int c = 0; c < kB; ++c)
            for (int i = 0; i < 16; ++i)
                k += bSeen[c][i];
        return k;
    }
};

template <class T>
struct Out {
    Status status;
    T beta, nu, kappa, rho;  // computed ||B||, ||N||, kappa_hat, rho_hat (0 if not reached)
    T Rhat[16];              // computed residual entries (valid when the residual was reached)
    T R[16];                 // returned scaled N (valid when the rescale was reached)
    bool residualReached, normsReached, rescaleReached;
};

template <class T, bool Vol>
struct Stored {
    using E = std::conditional_t<Vol, volatile T, T>;
    E N[16];
    E B[16];
};

// Evaluates the certificate. `Vol` selects the storage of N and B (S2 candidate: volatile).
// Hook records what each consumer read. runAll (test only) continues after a rejection so that
// every consumer runs; production behaviour is runAll == false.
template <class T, bool Vol, bool Hook, ResidualMode RM, class ProdB, class ProdN>
CERT_INLINE Out<T> evaluate(int e, T maxCondition, bool checkExponent, bool runAll, const ProdB& prodB,
                            const ProdN& prodN, Rec<T>* rec) {
    using Tr = Traits<T>;
    Out<T> o{};
    o.status = Status::Accept;
    o.residualReached = o.normsReached = o.rescaleReached = false;
    auto fail = [&](Status s) {  // records the first rejection
        if (o.status == Status::Accept)
            o.status = s;
    };
    if (checkExponent && (e < Tr::e_lo || e > Tr::e_hi)) {  // step 4
        fail(Status::RejExponent);
        if (!runAll)
            return o;
    }
    Stored<T, Vol> st;
    for (int i = 0; i < 16; ++i) {  // steps 5 and 10: one evaluation, one store per element
        const T b = prodB(i);
        st.B[i] = b;
        if constexpr (Hook)
            rec->prodB[i] = std::bit_cast<typename Tr::U>(b);
    }
    for (int i = 0; i < 16; ++i) {
        const T n = prodN(i);
        st.N[i] = n;
        if constexpr (Hook)
            rec->prodN[i] = std::bit_cast<typename Tr::U>(n);
    }
    auto rdN = [&]([[maybe_unused]] int c, int i) -> T {
        const T x = st.N[i];
        if constexpr (Hook)
            rec->noteN(c, i, x);
        return x;
    };
    auto rdB = [&]([[maybe_unused]] int c, int i) -> T {
        const T x = st.B[i];
        if constexpr (Hook)
            rec->noteB(c, i, x);
        return x;
    };

    bool nFinite = true;  // step 11: finite test of N
    for (int i = 0; i < 16; ++i)
        if (!std::isfinite(rdN(0, i)))
            nFinite = false;
    if (!nFinite) {
        fail(Status::RejNonFiniteN);
        if (!runAll)
            return o;
    }

    // steps 12-14: infinity norms; row sums left to right; maximum by sequential comparison
    T beta = 0, nu = 0;
    for (int r = 0; r < 4; ++r) {
        T sb = std::fabs(rdB(0, 4 * r));
        sb = sb + std::fabs(rdB(0, 4 * r + 1));
        sb = sb + std::fabs(rdB(0, 4 * r + 2));
        sb = sb + std::fabs(rdB(0, 4 * r + 3));
        T sn = std::fabs(rdN(1, 4 * r));
        sn = sn + std::fabs(rdN(1, 4 * r + 1));
        sn = sn + std::fabs(rdN(1, 4 * r + 2));
        sn = sn + std::fabs(rdN(1, 4 * r + 3));
        if (r == 0) {
            beta = sb;
            nu = sn;
        } else {
            if (sb > beta)
                beta = sb;
            if (sn > nu)
                nu = sn;
        }
    }
    o.beta = beta;
    o.nu = nu;
    o.normsReached = true;
    const T kappa = beta * nu;
    o.kappa = kappa;
    if (!std::isfinite(kappa)) {
        fail(Status::RejKappaNonFinite);
        if (!runAll)
            return o;
    } else if (!(kappa <= maxCondition)) {
        fail(Status::RejMaxCond);
        if (!runAll)
            return o;
    }
    const T guard = T(1) / (T(16) * std::numeric_limits<T>::epsilon());  // power of two, exact
    if (!(kappa <= guard)) {                                             // step 15; NaN rejects
        fail(Status::RejGuard);
        if (!runAll)
            return o;
    }

    // steps 16-18
    T rho = 0;
    for (int i = 0; i < 4; ++i) {
        T rowsum = 0;
        for (int j = 0; j < 4; ++j) {
            const T b0 = rdB(1, 4 * i), b1 = rdB(1, 4 * i + 1), b2 = rdB(1, 4 * i + 2), b3 = rdB(1, 4 * i + 3);
            const T n0 = rdN(2, j), n1 = rdN(2, 4 + j), n2 = rdN(2, 8 + j), n3 = rdN(2, 12 + j);
            T s;
            if constexpr (RM == ResidualMode::Plain) {
                s = b0 * n0 + b1 * n1;
                s = s + b2 * n2;
                s = s + b3 * n3;
            } else {
                s = std::fma(b1, n1, b0 * n0);
                s = std::fma(b2, n2, s);
                s = std::fma(b3, n3, s);
            }
            s = s - T(i == j ? 1 : 0);
            o.Rhat[4 * i + j] = s;
            const T a = std::fabs(s);
            rowsum = (j == 0) ? a : rowsum + a;
        }
        if (i == 0)
            rho = rowsum;
        else if (rowsum > rho)
            rho = rowsum;
    }
    o.rho = rho;
    o.residualReached = true;
    if (!(rho <= T(0.5))) {  // written so that NaN rejects
        fail(Status::RejResidual);
        if (!runAll)
            return o;
    }

    // steps 19-20: R = scalbn(N, -e); finiteness test
    bool rFinite = true;
    for (int i = 0; i < 16; ++i) {
        const T r = std::scalbn(rdN(3, i), -e);
        o.R[i] = r;
        if (!std::isfinite(r))
            rFinite = false;
    }
    o.rescaleReached = true;
    if (!rFinite)
        fail(Status::RejRescaleNonFinite);
    return o;
}

}  // namespace cert
