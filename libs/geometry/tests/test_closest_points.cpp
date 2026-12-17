// SPDX-License-Identifier: Apache-2.0
//
// Closest points and distance of two segments (TECHNICAL_SPECIFICATION §8.5.5.2, §8.5.6.13;
// the G-10 segment-pair tests of §8.5.7, with the definitions approved on 2026-12-16). Also part
// of the contraction build (test FP2). The line-pair tests are deferred with that operation.
//
// The floating-point accuracy of the segment-pair results is UNVERIFIED (§8.5.6.12, row 58). Every
// equality asserted on a library result here is for inputs on which the specified operation
// sequence is exact, or whose result it fixes; none is an accuracy guarantee for other inputs.

#include <arnsf/geometry/closest_points.hpp>

#include "segment_pair_steps.hpp"

#include <arnsf_test/exact.hpp>
#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <set>
#include <tuple>
#include <type_traits>
#include <utility>

using namespace arnsf::geometry;
using arnsf::math::Vector3;
using arnsf_test::exact;
using arnsf_test::Rational;
namespace gd = arnsf::geometry::detail;

static_assert(!noexcept(closestPoints(Segmentd{}, Segmentd{})));
static_assert(!noexcept(distance(Segmentd{}, Segmentd{})));
static_assert(std::is_same_v<decltype(closestPoints(Segmentf{}, Segmentf{})), ClosestPointPairf>);
static_assert(std::is_same_v<decltype(distance(Segmentf{}, Segmentf{})), float>);

namespace {

constexpr int kBits = 200;

#ifdef ARNSF_TEST_CONTRACTION_EFFECTIVE
constexpr bool kContracted = true;
#else
constexpr bool kContracted = false;
#endif

template <class T>
inline constexpr T kEps = std::numeric_limits<T>::epsilon();

// ---------------------------------------------------------------------------------------------
// Exact arithmetic.

struct ExactVector {
    Rational x, y, z;
};

/// `exact(x)` with a short denominator: the oracle does not reduce its fractions, so the 2^52 of a
/// plain conversion would grow through every product.
template <class T>
Rational lean(T x) {
    double m = static_cast<double>(x);
    int k = 0;
    while (m != std::trunc(m)) {
        m *= 2;
        ++k;
    }
    if (std::abs(m) < 0x1p62) {
        return Rational(static_cast<std::int64_t>(m)).timesPow2(-k);
    }
    return exact(x);
}

template <class T>
ExactVector exactVector(const Vector3<T>& v) {
    return {lean(v.x), lean(v.y), lean(v.z)};
}

ExactVector operator-(const ExactVector& a, const ExactVector& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

Rational dot(const ExactVector& a, const ExactVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Rational squaredCrossNorm(const ExactVector& a, const ExactVector& b) {
    const ExactVector c{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    return dot(c, c);
}

ExactVector along(const ExactVector& origin, const ExactVector& w, const Rational& t) {
    return {origin.x + w.x * t, origin.y + w.y * t, origin.z + w.z * t};
}

Rational clampUnit(const Rational& x) {
    if (x < Rational(0)) {
        return Rational(0);
    }
    if (Rational(1) < x) {
        return Rational(1);
    }
    return x;
}

/// The exact quantities of §8.5.6.13.
struct ExactPair {
    ExactVector p0, q0, u, v, r;
    Rational a, b, c, d, e;
};

template <class T>
ExactPair exactPair(const Segment<T>& first, const Segment<T>& second) {
    ExactPair p;
    p.p0 = exactVector(first.start);
    p.q0 = exactVector(second.start);
    p.u = exactVector(first.end) - p.p0;
    p.v = exactVector(second.end) - p.q0;
    p.r = p.p0 - p.q0;
    p.a = dot(p.u, p.u);
    p.b = dot(p.u, p.v);
    p.c = dot(p.v, p.v);
    p.d = dot(p.u, p.r);
    p.e = dot(p.v, p.r);
    return p;
}

Rational squaredDistanceAt(const ExactPair& p, const Rational& s, const Rational& t) {
    const ExactVector difference = along(p.p0, p.u, s) - along(p.q0, p.v, t);
    return dot(difference, difference);
}

/// The clamped projection on a segment (start, direction); 0 for a zero length.
Rational projection(const ExactVector& x, const ExactVector& start, const ExactVector& w) {
    const Rational length = dot(w, w);
    return length.isZero() ? Rational(0) : clampUnit(dot(x - start, w) / length);
}

/// D*², the exact minimum: the four endpoints with their clamped projections and the stationary
/// point (§8.5.7, "Segment pairs").
Rational exactMinimum(const ExactPair& p) {
    const Rational zero(0);
    const Rational one(1);
    Rational best = squaredDistanceAt(p, zero, projection(p.p0, p.q0, p.v));
    const auto consider = [&](const Rational& s, const Rational& t) {
        const Rational value = squaredDistanceAt(p, s, t);
        if (value < best) {
            best = value;
        }
    };
    consider(one, projection(along(p.p0, p.u, one), p.q0, p.v));
    consider(projection(p.q0, p.p0, p.u), zero);
    consider(projection(along(p.q0, p.v, one), p.p0, p.u), one);
    const Rational delta = p.a * p.c - p.b * p.b;
    if (!delta.isZero()) {
        const Rational s = (p.b * p.e - p.c * p.d) / delta;
        const Rational t = (p.a * p.e - p.b * p.d) / delta;
        if (zero <= s && s <= one && zero <= t && t <= one) {
            consider(s, t);
        }
    }
    return best;
}

struct ExactParameters {
    Rational s, t;
};

/// R2 in exact arithmetic; u and v nonzero.
ExactParameters exactR2(const ExactPair& p) {
    const Rational c0 = clampUnit((Rational(0) - p.d) / p.a);
    const Rational c1 = clampUnit((p.b - p.d) / p.a);
    const Rational s = (c0 + c1).timesPow2(-1);
    return {s, clampUnit((p.b * s + p.e) / p.c)};
}

/// `num / den` in lowest terms has a power-of-two denominator.
bool isDyadic(const Rational& x) {
    arnsf_test::BigInt a = x.num().abs();
    arnsf_test::BigInt b = x.den();
    if (a.isZero()) {
        return true;
    }
    // Remove the power of two from the denominator; the odd part must divide the numerator.
    int shift = 0;
    while (b.shiftedRight(shift + 1).shiftedLeft(shift + 1) == b) {
        ++shift;
    }
    const arnsf_test::BigInt odd = b.shiftedRight(shift);
    // Euclid on (a, odd) by shift-and-subtract.
    arnsf_test::BigInt remainder = a;
    for (int k = remainder.bitLength() - odd.bitLength(); k >= 0; --k) {
        const arnsf_test::BigInt step = odd.shiftedLeft(k);
        if (step <= remainder) {
            remainder = remainder - step;
        }
    }
    return remainder.isZero();
}

// ---------------------------------------------------------------------------------------------
// Inputs and bits.

template <class T>
Vector3<T> vec(double x, double y, double z) {
    return {static_cast<T>(x), static_cast<T>(y), static_cast<T>(z)};
}

template <class T>
using Bits = std::conditional_t<std::is_same_v<T, float>, std::uint32_t, std::uint64_t>;

template <class T>
Bits<T> bits(T x) {
    return std::bit_cast<Bits<T>>(x);
}

template <class T>
std::array<Bits<T>, 8> bits(const ClosestPointPair<T>& p) {
    return {bits(p.pointOnFirst.x),
            bits(p.pointOnFirst.y),
            bits(p.pointOnFirst.z),
            bits(p.pointOnSecond.x),
            bits(p.pointOnSecond.y),
            bits(p.pointOnSecond.z),
            bits(p.s),
            bits(p.t)};
}

/// One row of the SS table: expected values as doubles (all exact in both types).
struct Case {
    const char* id;
    std::array<double, 3> p0, p1, q0, q1;
    double s, t;
    std::array<double, 3> a, b;
    int squaredDistance;
};

constexpr std::array<Case, 15> kCases{{
    {"SS-1", {0, 0, 0}, {4, 0, 0}, {1, 1, 0}, {3, 1, 0}, 0.5, 0.5, {2, 0, 0}, {2, 1, 0}, 1},
    {"SS-2", {0, 0, 0}, {1, 0, 0}, {3, 1, 0}, {5, 1, 0}, 1, 0, {1, 0, 0}, {3, 1, 0}, 5},
    {"SS-3", {0, 0, 0}, {1, 0, 0}, {3, 0, 0}, {5, 0, 0}, 1, 0, {1, 0, 0}, {3, 0, 0}, 4},
    {"SS-4", {0, 0, 0}, {1, 0, 0}, {1, 0, 0}, {2, 0, 0}, 1, 0, {1, 0, 0}, {1, 0, 0}, 0},
    {"SS-5", {0, 0, 0}, {2, 0, 0}, {1, 0, 0}, {3, 0, 0}, 0.75, 0.25, {1.5, 0, 0}, {1.5, 0, 0}, 0},
    {"SS-6", {0, 0, 0}, {4, 0, 0}, {1, 0, 0}, {2, 0, 0}, 0.375, 0.5, {1.5, 0, 0}, {1.5, 0, 0}, 0},
    {"SS-7", {0, 0, 0}, {2, 0, 0}, {0, 0, 0}, {2, 0, 0}, 0.5, 0.5, {1, 0, 0}, {1, 0, 0}, 0},
    {"SS-8", {0, 0, 0}, {2, 0, 0}, {3, 0, 0}, {1, 0, 0}, 0.75, 0.75, {1.5, 0, 0}, {1.5, 0, 0}, 0},
    {"SS-9", {0, 0, 0}, {2, 0, 0}, {2, 0, 0}, {0, 0, 0}, 0.5, 0.5, {1, 0, 0}, {1, 0, 0}, 0},
    {"SS-10", {1, 1, 0}, {1, 1, 0}, {0, 0, 0}, {2, 0, 0}, 0, 0.5, {1, 1, 0}, {1, 0, 0}, 1},
    {"SS-11", {0, 0, 0}, {2, 0, 0}, {3, 1, 0}, {3, 1, 0}, 1, 0, {2, 0, 0}, {3, 1, 0}, 2},
    {"SS-12", {0, 0, 0}, {0, 0, 0}, {0, 3, 4}, {0, 3, 4}, 0, 0, {0, 0, 0}, {0, 3, 4}, 25},
    {"SS-13", {0, 0, 0}, {2, 0, 0}, {1, 1, 0}, {1, 3, 0}, 0.5, 0, {1, 0, 0}, {1, 1, 0}, 1},
    {"SS-14", {0, 0, 0}, {1, 0, 0}, {2, 1, 0}, {2, 3, 0}, 1, 0, {1, 0, 0}, {2, 1, 0}, 2},
    {"SS-15", {-1, 0, 0}, {1, 0, 0}, {0, -1, 1}, {0, 1, 1}, 0.5, 0.5, {0, 0, 0}, {0, 0, 1}, 1},
}};

/// A signed axis permutation followed by a translation.
struct Motion {
    std::array<int, 3> axis{0, 1, 2};
    std::array<int, 3> sign{1, 1, 1};
    std::array<double, 3> shift{0, 0, 0};

    [[nodiscard]] std::array<double, 3> apply(const std::array<double, 3>& v) const {
        std::array<double, 3> out{};
        for (std::size_t i = 0; i < 3; ++i) {
            out[i] = sign[i] * v[static_cast<std::size_t>(axis[i])] + shift[i];
        }
        return out;
    }
};

/// The moved point in `T`, checked against the oracle: no coordinate was rounded.
template <class T>
Vector3<T> moved(const Motion& motion, const std::array<double, 3>& v) {
    const Vector3<T> source = vec<T>(v[0], v[1], v[2]);
    const std::array<T, 3> in{source.x, source.y, source.z};
    std::array<T, 3> out{};
    for (std::size_t i = 0; i < 3; ++i) {
        const T turned = static_cast<T>(motion.sign[i]) * in[static_cast<std::size_t>(motion.axis[i])];
        out[i] = turned + static_cast<T>(motion.shift[i]);
        REQUIRE(exact(out[i]) == exact(turned) + exact(motion.shift[i]));
    }
    return {out[0], out[1], out[2]};
}

template <class T>
void checkCase(const Case& c, const Motion& motion) {
    INFO(c.id);
    const Segment<T> first{moved<T>(motion, c.p0), moved<T>(motion, c.p1)};
    const Segment<T> second{moved<T>(motion, c.q0), moved<T>(motion, c.q1)};
    const ClosestPointPair<T> pair = closestPoints(first, second);
    CHECK(pair.s == static_cast<T>(c.s));
    CHECK(pair.t == static_cast<T>(c.t));
    CHECK(pair.pointOnFirst == moved<T>(motion, c.a));
    CHECK(pair.pointOnSecond == moved<T>(motion, c.b));
    CHECK(distance(first, second) == std::sqrt(static_cast<T>(c.squaredDistance)));

    // The oracle: the listed distance is the minimum, attained by the returned points.
    const ExactPair p = exactPair(first, second);
    const ExactVector difference = exactVector(pair.pointOnFirst) - exactVector(pair.pointOnSecond);
    CHECK(exactMinimum(p) == Rational(c.squaredDistance));
    CHECK(dot(difference, difference) == Rational(c.squaredDistance));
}

/// D2 for a pair, through the library's step, with the scaling of §8.5.6.4.
template <class T>
bool classifiedParallel(const Segment<T>& first, const Segment<T>& second) {
    const Vector3<T> u = gd::subtracted(first.end, first.start);
    const Vector3<T> v = gd::subtracted(second.end, second.start);
    return gd::testSegmentPair(gd::scaledBy(u, -gd::groupExponent(gd::maxAbs(u))),
                               gd::scaledBy(v, -gd::groupExponent(gd::maxAbs(v))))
        .parallel;
}

/// D2 recomputed by the test in the specified order.
template <class T>
bool recomputedParallel(const Segment<T>& first, const Segment<T>& second) {
    const auto scaled = [](const Segment<T>& s) {
        const T x = s.end.x - s.start.x;
        const T y = s.end.y - s.start.y;
        const T z = s.end.z - s.start.z;
        const int e = std::ilogb(std::fmax(std::fmax(std::abs(x), std::abs(y)), std::abs(z)));
        return std::array<T, 3>{std::scalbn(x, -e), std::scalbn(y, -e), std::scalbn(z, -e)};
    };
    const auto norm = [](const std::array<T, 3>& w) {
        const T m = std::fmax(std::fmax(std::abs(w[0]), std::abs(w[1])), std::abs(w[2]));
        if (m == T{0}) {
            return T{0};
        }
        const int e = std::ilogb(m);
        const T x = std::scalbn(w[0], -e);
        const T y = std::scalbn(w[1], -e);
        const T z = std::scalbn(w[2], -e);
        return std::scalbn(std::sqrt(x * x + y * y + z * z), e);
    };
    const std::array<T, 3> u = scaled(first);
    const std::array<T, 3> v = scaled(second);
    const std::array<T, 3> cross{u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
    return norm(cross) <= (T{4} * kEps<T>)*norm(u) * norm(v);
}

/// Replays procedure SP for a parallel pair, recording whether every operation was exact.
template <class T>
struct Replay {
    bool exactAll = true;

    void expect(T computed, const Rational& value) { exactAll = exactAll && exact(computed) == value; }
    T add(T a, T b) {
        const volatile T r = a + b;
        expect(r, exact(a) + exact(b));
        return r;
    }
    T sub(T a, T b) {
        const volatile T r = a - b;
        expect(r, exact(a) - exact(b));
        return r;
    }
    T mul(T a, T b) {
        const volatile T r = a * b;
        expect(r, exact(a) * exact(b));
        return r;
    }
    T div(T a, T b) {
        const volatile T r = a / b;
        exactAll = exactAll && exact(static_cast<T>(r)) * exact(b) == exact(a);
        return r;
    }
    T root(T x) {
        const volatile T r = std::sqrt(x);
        exactAll = exactAll && exact(static_cast<T>(r)) * exact(static_cast<T>(r)) == exact(x);
        return r;
    }
    T scale(T x, int k) {
        const volatile T r = std::scalbn(x, k);
        expect(r, exact(x).timesPow2(k));
        return r;
    }

    static int exponent(const Vector3<T>& v) {
        const T m = std::fmax(std::fmax(std::abs(v.x), std::abs(v.y)), std::abs(v.z));
        return m == T{0} ? 0 : std::ilogb(m);
    }
    Vector3<T> sub(const Vector3<T>& a, const Vector3<T>& b) { return {sub(a.x, b.x), sub(a.y, b.y), sub(a.z, b.z)}; }
    Vector3<T> scale(const Vector3<T>& v, int k) { return {scale(v.x, k), scale(v.y, k), scale(v.z, k)}; }
    T dotOf(const Vector3<T>& a, const Vector3<T>& b) {
        const T xy = add(mul(a.x, b.x), mul(a.y, b.y));
        return add(xy, mul(a.z, b.z));
    }
    T norm(const Vector3<T>& v) {
        if (v.x == T{0} && v.y == T{0} && v.z == T{0}) {
            return T{0};
        }
        const int e = exponent(v);
        const Vector3<T> s = scale(v, -e);
        return scale(root(dotOf(s, s)), e);
    }
    T quotient(T n, T d, int k) {
        if (n <= T{0}) {
            return T{0};
        }
        const int jn = std::ilogb(n);
        const int jd = std::ilogb(d);
        const T ratio = div(scale(n, -jn), scale(d, -jd));
        const int e = jn - jd + k;
        if (e >= 1) {
            return T{1};
        }
        if (e <= -1) {
            return scale(ratio, e);
        }
        return ratio > T{1} ? T{1} : ratio;
    }
    std::pair<T, int> mixed(T x, int p, T y, int q) {
        if (x == T{0} && y == T{0}) {
            return {T{0}, 0};
        }
        if (x == T{0}) {
            return {scale(y, -std::ilogb(y)), q + std::ilogb(y)};
        }
        if (y == T{0}) {
            return {scale(x, -std::ilogb(x)), p + std::ilogb(x)};
        }
        const int ex = p + std::ilogb(x);
        const int ey = q + std::ilogb(y);
        const int m = ex < ey ? ey : ex;
        const T large = scale(x, p - m);
        return {add(large, scale(y, q - m)), m};
    }

    ClosestPointPair<T> run(const Segment<T>& first, const Segment<T>& second) {
        const Vector3<T> u = sub(first.end, first.start);
        const Vector3<T> v = sub(second.end, second.start);
        const Vector3<T> r = sub(first.start, second.start);
        const int eu = exponent(u);
        const int ev = exponent(v);
        const int er = exponent(r);
        const Vector3<T> us = scale(u, -eu);
        const Vector3<T> vs = scale(v, -ev);
        const Vector3<T> rs = scale(r, -er);
        const T a = dotOf(us, us);
        const T b = dotOf(us, vs);
        const T c = dotOf(vs, vs);
        const T d = dotOf(us, rs);
        const T e = dotOf(vs, rs);
        const Vector3<T> cross{sub(mul(us.y, vs.z), mul(us.z, vs.y)), sub(mul(us.z, vs.x), mul(us.x, vs.z)),
                               sub(mul(us.x, vs.y), mul(us.y, vs.x))};
        const T crossNorm = norm(cross);
        const T normU = norm(us);
        const T threshold = mul(mul(T{4} * kEps<T>, normU), norm(vs));
        REQUIRE(crossNorm <= threshold);

        const T c0 = quotient(-d, a, er - eu);
        const std::pair<T, int> m = mixed(b, ev, -d, er);
        const T c1 = quotient(m.first, a, m.second - eu);
        const T s = mul(add(c0, c1), T(0.5));
        const std::pair<T, int> n = mixed(mul(b, s), eu, e, er);
        const T t = quotient(n.first, c, n.second - ev);
        const Vector3<T> onFirst{add(first.start.x, mul(u.x, s)), add(first.start.y, mul(u.y, s)),
                                 add(first.start.z, mul(u.z, s))};
        const Vector3<T> onSecond{add(second.start.x, mul(v.x, t)), add(second.start.y, mul(v.y, t)),
                                  add(second.start.z, mul(v.z, t))};
        return {onFirst, onSecond, s, t};
    }
};

/// A vector of integers in [−range, range].
template <class T>
Vector3<T> integerVector(arnsf_test::DeterministicRng& rng, int range) {
    const auto next = [&] {
        return static_cast<T>(static_cast<int>(rng.uniformInt(static_cast<std::uint64_t>(2 * range + 1))) - range);
    };
    const T x = next();
    const T y = next();
    const T z = next();
    return {x, y, z};
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// SS-1 to SS-17.

TEMPLATE_TEST_CASE("Segment pairs: hand-computed cases (SS-1 to SS-15)", "[geometry][closest]", float, double) {
    for (const Case& c : kCases) {
        checkCase<TestType>(c, Motion{});
    }
}

TEMPLATE_TEST_CASE("Segment pairs: argument order (SS-16)", "[geometry][closest]", float, double) {
    // SS-1, SS-5 and SS-15 with the arguments swapped.
    const std::array<Case, 3> swapped{{
        {"SS-16/1", {1, 1, 0}, {3, 1, 0}, {0, 0, 0}, {4, 0, 0}, 0.5, 0.5, {2, 1, 0}, {2, 0, 0}, 1},
        {"SS-16/5", {1, 0, 0}, {3, 0, 0}, {0, 0, 0}, {2, 0, 0}, 0.25, 0.75, {1.5, 0, 0}, {1.5, 0, 0}, 0},
        {"SS-16/15", {0, -1, 1}, {0, 1, 1}, {-1, 0, 0}, {1, 0, 0}, 0.5, 0.5, {0, 0, 1}, {0, 0, 0}, 1},
    }};
    for (const Case& c : swapped) {
        checkCase<TestType>(c, Motion{});
    }
}

TEMPLATE_TEST_CASE("Segment pairs: reversal of the second segment (SS-8)", "[geometry][closest]", float, double) {
    using T = TestType;
    const Segment<T> first{vec<T>(0, 0, 0), vec<T>(2, 0, 0)};
    const Segment<T> second{vec<T>(1, 0, 0), vec<T>(3, 0, 0)};
    const Segment<T> reversed{second.end, second.start};

    // (a) Exact arithmetic.
    const ExactPair forward = exactPair(first, second);
    const ExactPair backward = exactPair(first, reversed);
    const ExactParameters x = exactR2(forward);
    const ExactParameters y = exactR2(backward);
    REQUIRE(x.s == y.s);
    REQUIRE(y.t == Rational(1) - x.t);

    // (b) Bitwise, after checking that every operation of both runs is exact.
    Replay<T> one;
    Replay<T> two;
    const ClosestPointPair<T> replayedForward = one.run(first, second);
    const ClosestPointPair<T> replayedBackward = two.run(first, reversed);
    REQUIRE(one.exactAll);
    REQUIRE(two.exactAll);
    const ClosestPointPair<T> a = closestPoints(first, second);
    const ClosestPointPair<T> b = closestPoints(first, reversed);
    REQUIRE(bits(a) == bits(replayedForward));
    REQUIRE(bits(b) == bits(replayedBackward));
    // Both points and s bitwise; index 7 is t.
    const std::array<Bits<T>, 8> forwardBits = bits(a);
    const std::array<Bits<T>, 8> backwardBits = bits(b);
    for (std::size_t i = 0; i < 7; ++i) {
        CHECK(forwardBits[i] == backwardBits[i]);
    }
    CHECK(exact(b.t) == Rational(1) - exact(a.t));
}

TEMPLATE_TEST_CASE("Segment pairs: signed axis permutations and translations (SS-17a)", "[geometry][closest]", float,
                   double) {
    constexpr std::array<std::array<int, 3>, 6> permutations{
        {{0, 1, 2}, {1, 2, 0}, {2, 0, 1}, {0, 2, 1}, {2, 1, 0}, {1, 0, 2}}};
    constexpr std::array<std::array<double, 3>, 4> shifts{
        {{0, 0, 0}, {8, -16, 32}, {1024, 1024, -1024}, {-1048576, 0, 1048576}}};
    int rotations = 0;
    for (std::size_t k = 0; k < permutations.size(); ++k) {
        const int parity = k < 3 ? 1 : -1;
        for (int mask = 0; mask < 8; ++mask) {
            const std::array<int, 3> sign{(mask & 1) != 0 ? -1 : 1, (mask & 2) != 0 ? -1 : 1, (mask & 4) != 0 ? -1 : 1};
            if (parity * sign[0] * sign[1] * sign[2] != 1) {
                continue;
            }
            ++rotations;
            for (const auto& shift : shifts) {
                for (const Case& c : kCases) {
                    checkCase<TestType>(c, Motion{permutations[k], sign, shift});
                }
            }
        }
    }
    REQUIRE(rotations == 24);
}

TEMPLATE_TEST_CASE("Segment pairs: general rotations, observation only (SS-17b)", "[geometry][closest]", float,
                   double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng{17};
    double largest = 0;
    for (int i = 0; i < 20; ++i) {
        arnsf::math::Transform<T> motion;
        motion.rotation = arnsf_test::randomUnitQuaternion<T>(rng);
        motion.translation = arnsf_test::randomVector<T>(rng, 4.0);
        for (const Case& c : kCases) {
            const Segment<T> first{vec<T>(c.p0[0], c.p0[1], c.p0[2]), vec<T>(c.p1[0], c.p1[1], c.p1[2])};
            const Segment<T> second{vec<T>(c.q0[0], c.q0[1], c.q0[2]), vec<T>(c.q1[0], c.q1[1], c.q1[2])};
            const T value = distance(transformed(motion, first), transformed(motion, second));
            const double change =
                std::abs(static_cast<double>(value) - std::sqrt(static_cast<double>(c.squaredDistance)));
            largest = change > largest ? change : largest;
        }
    }
    WARN("observation, not asserted: largest change of the distance under general rotations = " << largest);
}

// ---------------------------------------------------------------------------------------------
// Exact oracle: R2-LEM, SSA-EX, BND-1. SB-1 is not implemented: the expression of P7 that derives
// the K5 constants is not recorded (§8.5.7).

TEST_CASE("R2 attains the minimum within 2 sigma |v| in exact arithmetic (R2-LEM)", "[geometry][closest]") {
    arnsf_test::DeterministicRng rng{48};
    int strict = 0;
    for (int i = 0; i < 1500; ++i) {
        const Vector3<double> p0 = integerVector<double>(rng, 6);
        const Vector3<double> u = integerVector<double>(rng, 6);
        const Vector3<double> q0 = integerVector<double>(rng, 6);
        // Half of the cases are nearly parallel.
        Vector3<double> v = integerVector<double>(rng, 6);
        if (i % 2 == 0) {
            const Vector3<double> tilt = integerVector<double>(rng, 1);
            v = {u.x * 64 + tilt.x, u.y * 64 + tilt.y, u.z * 64 + tilt.z};
        }
        const Segment<double> first{p0, {p0.x + u.x, p0.y + u.y, p0.z + u.z}};
        const Segment<double> second{q0, {q0.x + v.x, q0.y + v.y, q0.z + v.z}};
        const ExactPair p = exactPair(first, second);
        if (p.a.isZero() || p.c.isZero()) {
            continue;
        }
        const ExactParameters r2 = exactR2(p);
        const Rational value = squaredDistanceAt(p, r2.s, r2.t);
        const Rational minimum = exactMinimum(p);
        REQUIRE(minimum <= value);
        if (value == minimum) {
            continue;
        }
        ++strict;
        const Rational sigmaV = squaredCrossNorm(p.u, p.v) / p.a;  // (σ‖v‖)²
        REQUIRE(arnsf_test::sqrtUpperBound(value, kBits) <=
                arnsf_test::sqrtLowerBound(minimum, kBits) + arnsf_test::sqrtLowerBound(sigmaV, kBits).timesPow2(1));
    }
    REQUIRE(strict > 0);
}

TEST_CASE("SS-A is the exact minimizer and its branches agree (SSA-EX, BND-1)", "[geometry][closest]") {
    arnsf_test::DeterministicRng rng{49};
    std::set<std::tuple<int, int, int>> cells;  // sign of b; s at 0, inside, 1; the same for t
    std::set<std::tuple<int, int, int>> libraryCells;
    int lowerBoundary = 0;
    int upperBoundary = 0;
    const Rational zero(0);
    const Rational one(1);
    const auto place = [&](const Rational& x) { return x == zero ? 0 : (x == one ? 2 : 1); };
    for (int i = 0; i < 10000; ++i) {
        const Segment<double> first{integerVector<double>(rng, 2), integerVector<double>(rng, 2)};
        const Segment<double> second{integerVector<double>(rng, 2), integerVector<double>(rng, 2)};
        const ExactPair p = exactPair(first, second);
        const Rational delta = p.a * p.c - p.b * p.b;  // an integer: the denominator is 1
        if (delta.isZero()) {
            continue;
        }
        const Rational s1 = clampUnit((p.b * p.e - p.c * p.d) / delta);
        const Rational t1 = (p.b * s1 + p.e) / p.c;
        Rational s = s1;
        Rational t = t1;
        if (t1 < zero) {
            s = clampUnit((zero - p.d) / p.a);
            t = zero;
        } else if (one < t1) {
            s = clampUnit((p.b - p.d) / p.a);
            t = one;
        }
        REQUIRE(squaredDistanceAt(p, s, t) == exactMinimum(p));

        // BND-1: at t1 = 0 or 1 both branches give the same s.
        if (t1 == zero) {
            REQUIRE(s1 == clampUnit((zero - p.d) / p.a));
            ++lowerBoundary;
        }
        if (t1 == one) {
            REQUIRE(s1 == clampUnit((p.b - p.d) / p.a));
            ++upperBoundary;
        }

        const std::tuple<int, int, int> cell{p.b.sign(), place(s), place(t)};
        cells.insert(cell);

        // For these small integers every operation that affects the result is exact if the
        // parameters are dyadic and Δ is a perfect square (Δ̂ is the square of a computed norm, §8.5.6.13).
        const arnsf_test::BigInt root = arnsf_test::isqrt(delta.num());
        if (root * root == delta.num() && isDyadic(s1) && isDyadic(s) && isDyadic(t)) {
            const ClosestPointPair<double> pair = closestPoints(first, second);
            REQUIRE(exact(pair.s) == s);
            REQUIRE(exact(pair.t) == t);
            const auto narrow = [](const Segmentd& segment) {
                return Segmentf{vec<float>(segment.start.x, segment.start.y, segment.start.z),
                                vec<float>(segment.end.x, segment.end.y, segment.end.z)};
            };
            const ClosestPointPair<float> single = closestPoints(narrow(first), narrow(second));
            REQUIRE(exact(single.s) == s);
            REQUIRE(exact(single.t) == t);
            libraryCells.insert(cell);
        }
    }
    REQUIRE(cells.size() == 27);  // b > 0, b < 0, b = 0; interior, all edges and corners
    REQUIRE(libraryCells.size() == 27);
    REQUIRE(lowerBoundary > 0);
    REQUIRE(upperBoundary > 0);
}

// ---------------------------------------------------------------------------------------------
// MS and QC.

TEMPLATE_TEST_CASE("Mixed sum against the oracle (MS-1)", "[geometry][closest]", float, double) {
    using T = TestType;
    constexpr int emin = std::numeric_limits<T>::min_exponent - 1;
    constexpr int digits = std::numeric_limits<T>::digits;
    const Rational u = Rational(1).timesPow2(-digits);
    const Rational lambda = Rational(1).timesPow2(emin - digits);
    const auto check = [&](T x, int p, T y, int q) {
        const gd::Scaled<T> n = gd::mixedSum(x, p, y, q);
        const Rational sum = exact(x).timesPow2(p) + exact(y).timesPow2(q);
        REQUIRE(std::abs(n.value) < T{4});
        const Rational value = sum.timesPow2(-n.exponent);
        const Rational computed = exact(n.value);
        REQUIRE(computed.sign() == value.sign());
        REQUIRE((computed - value).abs() <= (u + lambda.timesPow2(1)) * value.abs());
    };
    const T tiny = std::numeric_limits<T>::denorm_min();
    const T below2 = T{2} - kEps<T>;
    const std::array<T, 9> values{
        T{0}, T{1}, -T{1}, below2, -below2, T{3}, tiny, -tiny, std::numeric_limits<T>::min() - tiny};
    const int range = 2 * std::numeric_limits<T>::max_exponent;
    const std::array<int, 9> exponents{-range, emin, -digits - 2, -1, 0, 1, digits, digits + 2, range};
    for (const T x : values) {
        for (const T y : values) {
            for (const int p : exponents) {
                for (const int q : {0, p, p + 1, p - digits, -p}) {
                    check(x, p, y, q);
                }
            }
        }
    }
    // Exact and near cancellation, and random terms.
    arnsf_test::DeterministicRng rng{52};
    for (int i = 0; i < 2000; ++i) {
        const T x = static_cast<T>(rng.uniform(-4.0, 4.0));
        const int p = static_cast<int>(rng.uniformInt(81)) - 40;
        check(x, p, -x, p);
        check(x, p, -std::scalbn(x, 3), p - 3);
        check(x, p, -std::nextafter(x, T{0}), p);
        check(x, p, static_cast<T>(rng.uniform(-4.0, 4.0)), p + static_cast<int>(rng.uniformInt(121)) - 60);
    }
}

TEST_CASE("Mixed sum scales each term by its own magnitude (MS-2)", "[geometry][closest]") {
    const gd::Scaled<double> n = gd::mixedSum(0x1p-1074, 1000, 1.0, -100);
    REQUIRE(n.value == 1.0 + 0x1p-26);
    REQUIRE(n.exponent == -74);
}

TEMPLATE_TEST_CASE("Quotient classification (QC-1)", "[geometry][closest]", float, double) {
    using T = TestType;
    using Kind = typename gd::Quotient<T>::Kind;
    const auto value = [](T n, T d, int k) {
        const gd::Quotient<T> q = gd::classifyQuotient(n, d, k);
        REQUIRE(q.kind == Kind::Value);
        return q.value;
    };
    const auto above = [](T n, T d, int k) { return gd::classifyQuotient(n, d, k).kind == Kind::Above; };
    const T tiny = std::numeric_limits<T>::denorm_min();
    const T next = T{1} + kEps<T>;
    const T below2 = T{2} - kEps<T>;

    // E = −1, 0, 1.
    REQUIRE(value(T{3}, T{2}, -2) == T(0.375));
    REQUIRE(value(T{1}, T{1}, -1) == T(0.5));
    REQUIRE(value(T{1}, T{1}, 0) == T{1});
    REQUIRE(value(T{1}, T(1.5), 0) == T{1} / T(1.5));
    REQUIRE(above(T(1.5), T{1}, 0));
    REQUIRE(above(T{1}, T{1}, 1));

    // No floating-point inputs give a quotient in (1, 1 + u] (§8.5.7): the nearest ones above 1
    // on each side of the choice of E are (2 − ε)/(2 − 2ε) (E = 0) and 2/(2 − ε) (E = 1).
    REQUIRE(above(below2, T{2} - T{2} * kEps<T>, 0));
    REQUIRE(above(next, T{1}, 0));
    REQUIRE(above(T{1}, below2, 1));
    REQUIRE(value(below2, T{1}, -1) == T{1} - kEps<T> / T{2});

    // n = 0 and n < 0.
    REQUIRE(bits(value(T{0}, T{1}, 0)) == bits(T{0}));
    REQUIRE(bits(value(-T{0}, T{1}, 0)) == bits(T{0}));
    REQUIRE(gd::classifyQuotient(-tiny, T{1}, 4000).kind == Kind::Below);
    REQUIRE(gd::clampedQuotient(-T{1}, T{1}, 0) == T{0});
    REQUIRE(gd::clampedQuotient(T{2}, T{1}, 0) == T{1});

    // Subnormal n.
    const int lowest = std::numeric_limits<T>::min_exponent - std::numeric_limits<T>::digits;
    REQUIRE(value(tiny, T{1}, 0) == tiny);
    REQUIRE(value(tiny, T{1}, -lowest) == T{1});
    REQUIRE(value(tiny, T{2}, -lowest) == T(0.5));
}

// ---------------------------------------------------------------------------------------------
// Classification: D2-G1, D2-SB, D2-CERT.

TEMPLATE_TEST_CASE("Exactly parallel segments are classified parallel (D2-G1)", "[geometry][closest]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng{50};
    // w − w·small needs more bits than the type has, so the components of the first difference are
    // rounded each in its own way and the computed cross product need not vanish.
    const T small = std::scalbn(T{1}, std::is_same_v<T, float> ? -20 : -50);
    int nonzeroCross = 0;
    for (int i = 0; i < 2000; ++i) {
        const Vector3<T> w = integerVector<T>(rng, 1023);
        if (w == Vector3<T>{}) {
            continue;
        }
        const Segment<T> rounded{w, {w.x * small, w.y * small, w.z * small}};
        const Segment<T> second{{}, {w.x * T{3}, w.y * T{3}, w.z * T{3}}};
        const Segment<T> opposite{{}, {-w.x * T{5}, -w.y * T{5}, -w.z * T{5}}};
        REQUIRE(classifiedParallel(rounded, second));
        REQUIRE(classifiedParallel(rounded, opposite));
        REQUIRE(classifiedParallel(second, opposite));
        const Vector3<T> u = gd::subtracted(rounded.end, rounded.start);
        nonzeroCross += gd::crossProduct(u, second.end) == Vector3<T>{} ? 0 : 1;
    }
    REQUIRE(nonzeroCross > 0);
}

TEMPLATE_TEST_CASE("The guarantees of D2 (D2-SB, D2-CERT)", "[geometry][closest]", float, double) {
    using T = TestType;
    const Rational eps = exact(kEps<T>);
    const Rational upper = Rational(68285) * eps / Rational(10000);
    const Rational lower = Rational(11715) * eps / Rational(10000);
    arnsf_test::DeterministicRng rng{51};
    int parallel = 0;
    int nonParallel = 0;
    int roundedParallel = 0;  // pairs whose first difference was rounded
    int roundedNonParallel = 0;
    for (int i = 0; i < 4000; ++i) {
        const Vector3<T> u = arnsf_test::randomVector<T>(rng, 2.0);
        // v is u with each component moved by a few units in its last place.
        const int spread = 1 + i % 12;
        const auto nudge = [&](T x) {
            const int steps = static_cast<int>(rng.uniformInt(static_cast<std::uint64_t>(2 * spread + 1))) - spread;
            const T toward = steps < 0 ? -std::numeric_limits<T>::infinity() : std::numeric_limits<T>::infinity();
            for (int k = 0; k < std::abs(steps); ++k) {
                x = std::nextafter(x, toward);
            }
            return x;
        };
        const Vector3<T> v{nudge(u.x), nudge(u.y), nudge(u.z)};
        // Every other first segment is moved off the origin by a small offset: its end and its
        // difference are rounded, and its exact direction stays close to u.
        const Vector3<T> start = i % 2 == 0 ? Vector3<T>{} : arnsf_test::randomVector<T>(rng, 0x1p-12);
        const Segment<T> first{start, {start.x + u.x, start.y + u.y, start.z + u.z}};
        const Segment<T> second{{}, v};
        const ExactPair p = exactPair(first, second);
        const Rational squaredSine = squaredCrossNorm(p.u, p.v) / (p.a * p.c);
        const Vector3<T> computed = gd::subtracted(first.end, first.start);
        const bool rounded = exact(computed.x) != p.u.x || exact(computed.y) != p.u.y || exact(computed.z) != p.u.z;
        if (classifiedParallel(first, second)) {
            ++parallel;
            roundedParallel += rounded ? 1 : 0;
            REQUIRE(squaredSine <= upper * upper);
        } else {
            ++nonParallel;
            roundedNonParallel += rounded ? 1 : 0;
            REQUIRE(lower * lower < squaredSine);
        }
    }
    REQUIRE(parallel > 0);
    REQUIRE(nonParallel > 0);
    REQUIRE(roundedParallel > 0);
    REQUIRE(roundedNonParallel > 0);
}

// ---------------------------------------------------------------------------------------------
// Near-parallel representative: CE-1, CE-2, NP-1, NP-2.

TEMPLATE_TEST_CASE("A representative of a nearly parallel pair can be apart (CE-1)", "[geometry][closest]", float,
                   double) {
    using T = TestType;
    const int tilt = std::numeric_limits<T>::digits;  // 2^-53 (float 2^-24)
    const Segment<T> first{{}, vec<T>(1, 0, 0)};
    const Segment<T> second{{}, {T{1}, std::scalbn(T{1}, -tilt), T{0}}};
    REQUIRE(classifiedParallel(first, second));
    const ClosestPointPair<T> pair = closestPoints(first, second);
    CHECK(pair.s == T(0.5));
    CHECK(pair.t == T(0.5));
    CHECK(distance(first, second) == std::scalbn(T{1}, -tilt - 1));
    CHECK(exactMinimum(exactPair(first, second)).isZero());
}

TEST_CASE("The same at a large scale and with an offset (CE-1 x 2^60, CE-2)", "[geometry][closest]") {
    const Segmentd big{{}, {0x1p60, 0.0, 0.0}};
    const Segmentd tilted{{}, {0x1p60, 0x1p7, 0.0}};
    CHECK(classifiedParallel(big, tilted));
    CHECK(distance(big, tilted) == 64.0);
    CHECK(exactMinimum(exactPair(big, tilted)).isZero());

    const Segmentd first{{}, {1.0, 0.0, 0.0}};
    const Segmentd crossing{{0.0, -0x1p-55, 0.0}, {1.0, 0x1.8p-54, 0.0}};
    CHECK(classifiedParallel(first, crossing));
    CHECK(distance(first, crossing) == 0x1p-55);
    const ExactPair p = exactPair(first, crossing);
    CHECK(squaredDistanceAt(p, Rational(1).timesPow2(-2), Rational(1).timesPow2(-2)).isZero());
}

TEMPLATE_TEST_CASE("A slightly tilted pair above the D2 threshold (NP-1)", "[geometry][closest]", float, double) {
    using T = TestType;
    const T tilt = std::scalbn(T{1}, std::is_same_v<T, float> ? -10 : -20);
    const Segment<T> first{vec<T>(0, 0, 0), vec<T>(4, 0, 0)};
    const Segment<T> second{vec<T>(1, 1, 0), {T{3}, T{1} + tilt, T{0}}};
    // (a) The input lies on the intended side of D2.
    REQUIRE_FALSE(recomputedParallel(first, second));
    REQUIRE_FALSE(classifiedParallel(first, second));
    // (b) Observation only.
    const ClosestPointPair<T> pair = closestPoints(first, second);
    WARN("observation, not asserted: s = "
         << pair.s << ", t = " << pair.t << ", points (" << pair.pointOnFirst.x << ", " << pair.pointOnFirst.y << ", "
         << pair.pointOnFirst.z << ") and (" << pair.pointOnSecond.x << ", " << pair.pointOnSecond.y << ", "
         << pair.pointOnSecond.z << "), distance = " << distance(first, second)
         << " (exact minimum: s = 0.25, t = 0, points (1, 0, 0) and (1, 1, 0), distance 1)");
}

TEMPLATE_TEST_CASE("A slightly tilted pair below the D2 threshold (NP-2)", "[geometry][closest]", float, double) {
    using T = TestType;
    const Segment<T> first{vec<T>(0, -1, 0), vec<T>(4, -1, 0)};
    const Segment<T> second{vec<T>(1, 0, 0), {T{3}, std::scalbn(T{1}, -60), T{0}}};
    // (a)
    REQUIRE(recomputedParallel(first, second));
    REQUIRE(classifiedParallel(first, second));
    // (b) Exact arithmetic only.
    const ExactPair p = exactPair(first, second);
    const ExactParameters r2 = exactR2(p);
    REQUIRE(exactMinimum(p) == Rational(1));
    REQUIRE(arnsf_test::sqrtUpperBound(squaredDistanceAt(p, r2.s, r2.t), kBits) - Rational(1) <=
            arnsf_test::sqrtLowerBound(squaredCrossNorm(p.u, p.v) / p.a, kBits).timesPow2(1));
    // (c) Observation only.
    WARN("observation, not asserted: distance = " << distance(first, second) << " (exact minimum: 1)");
}

TEMPLATE_TEST_CASE("D2 at its threshold: equal is parallel, one step above is not", "[geometry][closest]", float,
                   double) {
    using T = TestType;
    // Scaled differences with N^(u) = 1 and N^(v) = 3/2 exactly, and a cross product (0, 0, y)
    // that is exact. The threshold (4 eps) N^(u) N^(v) is then exactly 6 eps. The two norms
    // differ, so a threshold that uses one norm twice is 4 eps or 9 eps instead. The order of the
    // factors cannot be observed: 4 eps is a power of two.
    const T threshold = T{6} * kEps<T>;
    const T above = std::nextafter(threshold, std::numeric_limits<T>::infinity());
    const Vector3<T> u{T{1}, T{0}, T{0}};
    const auto v = [](T y) { return Vector3<T>{T{1.5}, y, T{0}}; };
    REQUIRE(gd::scaledNorm(u) == T{1});
    REQUIRE(gd::scaledNorm(v(threshold)) == T{1.5});
    REQUIRE(gd::scaledNorm(v(above)) == T{1.5});
    REQUIRE(gd::crossProduct(u, v(threshold)) == Vector3<T>{T{0}, T{0}, threshold});
    REQUIRE(gd::crossProduct(u, v(above)) == Vector3<T>{T{0}, T{0}, above});
    // Both argument orders: the condition is symmetric in d1 and d2.
    CHECK(gd::testSegmentPair(u, v(threshold)).parallel);
    CHECK(gd::testSegmentPair(v(threshold), u).parallel);
    CHECK_FALSE(gd::testSegmentPair(u, v(above)).parallel);
    CHECK_FALSE(gd::testSegmentPair(v(above), u).parallel);
}

// ---------------------------------------------------------------------------------------------
// Range and consistency: RG-1, DC-1, DET-1.

TEMPLATE_TEST_CASE("Results are finite up to the range (RG-1)", "[geometry][closest]", float, double) {
    using T = TestType;
    const T big = std::numeric_limits<T>::max() / T{4};
    const std::array<T, 7> values{
        T{0}, T{1}, -T{1}, big, -big, std::numeric_limits<T>::denorm_min(), std::numeric_limits<T>::min()};
    arnsf_test::DeterministicRng rng{57};
    const auto point = [&] {
        const T x = values[static_cast<std::size_t>(rng.uniformInt(values.size()))];
        const T y = values[static_cast<std::size_t>(rng.uniformInt(values.size()))];
        const T z = values[static_cast<std::size_t>(rng.uniformInt(values.size()))];
        return Vector3<T>{x, y, z};
    };
    for (int i = 0; i < 20000; ++i) {
        Segment<T> first{point(), point()};
        Segment<T> second{point(), point()};
        if (i % 4 == 0) {
            second = {first.end, first.start};  // parallel, at the same magnitude
        }
        const ClosestPointPair<T> pair = closestPoints(first, second);
        REQUIRE(arnsf::math::isFinite(pair.pointOnFirst));
        REQUIRE(arnsf::math::isFinite(pair.pointOnSecond));
        REQUIRE((pair.s >= T{0} && pair.s <= T{1}));
        REQUIRE((pair.t >= T{0} && pair.t <= T{1}));
        REQUIRE(std::isfinite(distance(first, second)));
    }
}

TEMPLATE_TEST_CASE("Finite input outside the range gives an unspecified result without a fault", "[geometry][closest]",
                   float, double) {
    using T = TestType;
    const T max = std::numeric_limits<T>::max();
    const Segment<T> whole{{-max, -max, -max}, {max, max, max}};
    const Segment<T> other{{max, -max, max}, {max, max, -max}};
    // Nothing is asserted about the values (§8.5.6.0); the sanitizer builds check for faults.
    static_cast<void>(closestPoints(whole, other));
    static_cast<void>(distance(whole, other));
    static_cast<void>(distance(other, whole));
    const Segment<T> farPoint{{max, max, max}, {max, max, max}};
    const Segment<T> nearPoint{{-max, -max, -max}, {-max, -max, -max}};
    static_cast<void>(distance(farPoint, nearPoint));
    SUCCEED();
}

TEMPLATE_TEST_CASE("Distance is the length of the pair and results repeat (DC-1, DET-1)", "[geometry][closest]", float,
                   double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng{62};
    for (int i = 0; i < 2000; ++i) {
        const Segment<T> first{arnsf_test::randomVector<T>(rng, 10.0), arnsf_test::randomVector<T>(rng, 10.0)};
        const Segment<T> second{arnsf_test::randomVector<T>(rng, 10.0), arnsf_test::randomVector<T>(rng, 10.0)};
        const ClosestPointPair<T> pair = closestPoints(first, second);
        REQUIRE(bits(pair) == bits(closestPoints(first, second)));
        const T value = distance(first, second);
        REQUIRE(bits(value) == bits(distance(first, second)));
        // In the contraction build the test's own norm may be fused differently.
        if (!kContracted) {
            REQUIRE(bits(value) == bits(gd::scaledNorm(gd::subtracted(pair.pointOnFirst, pair.pointOnSecond))));
        }
    }
}
