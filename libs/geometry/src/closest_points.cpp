// SPDX-License-Identifier: Apache-2.0
//
// Procedure SP, the closest points of two segments (TECHNICAL_SPECIFICATION §8.5.6.13). The
// operation order follows the specification.

#include <arnsf/geometry/closest_points.hpp>

#include "scaling.hpp"
#include "segment_pair_steps.hpp"

#include <arnsf/core/assert.hpp>

#include <cmath>
#include <limits>

namespace arnsf::geometry {
namespace {

using detail::clampedQuotient;
using detail::mixedSum;
using detail::Scaled;

/// The parameters `s` of the first segment and `t` of the second.
template <class T>
struct Parameters {
    T s{};
    T t{};
};

/// The computed differences `u = P₁ − P₀`, `v = Q₁ − Q₀` and `r = P₀ − Q₀`, each scaled by its own
/// group exponent, and the scaled dot products (§8.5.6.13).
template <class T>
struct ScaledPair {
    math::Vector3<T> u{}, v{}, r{};
    int eu = 0, ev = 0, er = 0;
    T a{}, b{}, c{}, d{}, e{};
};

template <class T>
[[nodiscard]] ScaledPair<T> scaledPair(const math::Vector3<T>& u, const math::Vector3<T>& v,
                                       const math::Vector3<T>& r) noexcept {
    ScaledPair<T> p;
    p.eu = detail::groupExponent(detail::maxAbs(u));
    p.ev = detail::groupExponent(detail::maxAbs(v));
    p.er = detail::groupExponent(detail::maxAbs(r));  // r = 0 gives 0.
    p.u = detail::scaledBy(u, -p.eu);
    p.v = detail::scaledBy(v, -p.ev);
    p.r = detail::scaledBy(r, -p.er);
    p.a = detail::dotProduct(p.u, p.u);
    p.b = detail::dotProduct(p.u, p.v);
    p.c = detail::dotProduct(p.v, p.v);
    p.d = detail::dotProduct(p.u, p.r);
    p.e = detail::dotProduct(p.v, p.r);
    return p;
}

/// `clamp(−d/a)`: the parameter on the first segment closest to the start of the second.
template <class T>
[[nodiscard]] T projectionOfSecondStart(const ScaledPair<T>& p) noexcept {
    return clampedQuotient(-p.d, p.a, p.er - p.eu);
}

/// `clamp((b − d)/a)`: the parameter on the first segment closest to the end of the second.
template <class T>
[[nodiscard]] T projectionOfSecondEnd(const ScaledPair<T>& p) noexcept {
    const Scaled<T> m = mixedSum(p.b, p.ev, -p.d, p.er);
    return clampedQuotient(m.value, p.a, m.exponent - p.eu);
}

/// SS-A, for a pair that D2 certifies non-parallel.
template <class T>
[[nodiscard]] Parameters<T> nonParallel(const ScaledPair<T>& p, const detail::PairTest<T>& test) noexcept {
    using Kind = typename detail::Quotient<T>::Kind;
    const T delta = test.crossNorm * test.crossNorm;
    const T num = detail::dotProduct(test.cross, detail::crossProduct(p.v, p.r));
    const T s = clampedQuotient(num, delta, p.er - p.eu);
    const Scaled<T> n = mixedSum(p.b * s, p.eu, p.e, p.er);
    const detail::Quotient<T> t = detail::classifyQuotient(n.value, p.c, n.exponent - p.ev);
    if (t.kind == Kind::Below) {
        return {projectionOfSecondStart(p), T{0}};
    }
    if (t.kind == Kind::Above) {
        return {projectionOfSecondEnd(p), T{1}};
    }
    return {s, t.value};
}

/// R2, for a pair that D2 classifies parallel: the midpoint of the two projections.
template <class T>
[[nodiscard]] Parameters<T> parallel(const ScaledPair<T>& p) noexcept {
    const T s = (projectionOfSecondStart(p) + projectionOfSecondEnd(p)) * T(0.5);
    const Scaled<T> n = mixedSum(p.b * s, p.eu, p.e, p.er);
    return {s, clampedQuotient(n.value, p.c, n.exponent - p.ev)};
}

template <class T>
[[nodiscard]] bool isZero(const math::Vector3<T>& v) noexcept {
    return v.x == T{0} && v.y == T{0} && v.z == T{0};
}

/// The branches Z, SS-A and R2 for finite differences.
template <class T>
[[nodiscard]] Parameters<T> parametersOf(const math::Vector3<T>& u, const math::Vector3<T>& v,
                                         const math::Vector3<T>& r) noexcept {
    // Z: a zero-length segment gets parameter 0.
    if (isZero(u) && isZero(v)) {
        return {T{0}, T{0}};
    }
    const ScaledPair<T> p = scaledPair(u, v, r);
    if (isZero(u)) {
        return {T{0}, clampedQuotient(p.e, p.c, p.er - p.ev)};
    }
    if (isZero(v)) {
        return {projectionOfSecondStart(p), T{0}};
    }
    const detail::PairTest<T> test = detail::testSegmentPair(p.u, p.v);
    return test.parallel ? parallel(p) : nonParallel(p, test);
}

}  // namespace

template <class T>
ClosestPointPair<T> closestPoints(const Segment<T>& first, const Segment<T>& second) {
    ARNSF_ASSERT_EXPENSIVE(isValid(first));
    ARNSF_ASSERT_EXPENSIVE(isValid(second));

    const math::Vector3<T> u = detail::subtracted(first.end, first.start);
    const math::Vector3<T> v = detail::subtracted(second.end, second.start);
    const math::Vector3<T> r = detail::subtracted(first.start, second.start);
    // A difference overflows only outside the range Ω/4 (or for non-finite input with assertions
    // disabled); the result is then unspecified. The steps below need finite values: `ilogb` of an
    // infinity or a NaN would overflow the exponent arithmetic.
    if (!detail::allFinite(u) || !detail::allFinite(v) || !detail::allFinite(r)) {
        return {first.start, second.start, T{0}, T{0}};
    }
    const Parameters<T> p = parametersOf(u, v, r);
    return {detail::pointAt(first.start, u, p.s), detail::pointAt(second.start, v, p.t), p.s, p.t};
}

template <class T>
T distance(const Segment<T>& first, const Segment<T>& second) {
    const ClosestPointPair<T> pair = closestPoints(first, second);
    const math::Vector3<T> difference = detail::subtracted(pair.pointOnFirst, pair.pointOnSecond);
    // Outside the range Ω/4 the points can overflow and their difference can be a NaN, for which
    // the scaled norm must not take `ilogb`.
    if (!detail::allFinite(difference)) {
        return std::numeric_limits<T>::infinity();
    }
    return detail::scaledNorm(difference);
}

template ClosestPointPair<float> closestPoints(const Segment<float>&, const Segment<float>&);
template ClosestPointPair<double> closestPoints(const Segment<double>&, const Segment<double>&);
template float distance(const Segment<float>&, const Segment<float>&);
template double distance(const Segment<double>&, const Segment<double>&);

}  // namespace arnsf::geometry
