// SPDX-License-Identifier: Apache-2.0
//
// Ray and segment intersections with a triangle (TECHNICAL_SPECIFICATION §8.5.5.4, §8.5.6.7 to
// §8.5.6.10; ADR-039; tests RT1 to RT3, ST1, BT1 to BT3, PS-7, UF1, ZT1 to ZT5, ET-band,
// ET-cert, Orient, BC-3 to BC-6, BC-8 to BC-10, BW-1 to BW-3, Z-1 to Z-5, E-1 to E-6, VAR,
// B_T, and the triangle cases of S-zero and S-sub of §8.5.7). Also part of the contraction build
// (test FP2).
//
// `Trace` recomputes the deciding values in the specified operation order; certificates and bands
// are then checked in exact arithmetic. Tolerances marked as estimates are sanity checks for
// these inputs, not bounds: coplanar accuracy is CONDITIONAL and weight accuracy UNVERIFIED
// (§8.5.6.12).

#include <arnsf/geometry/intersection.hpp>

#include "hit_weights.hpp"

#include <arnsf_test/exact.hpp>
#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <type_traits>
#include <utility>
#include <variant>

using namespace arnsf::geometry;
using arnsf::math::Vector3;
using arnsf_test::exact;
using arnsf_test::Rational;

static_assert(std::is_same_v<std::variant_alternative_t<0, RayTriangleIntersection<float>>, NoIntersection>);
static_assert(std::is_same_v<SegmentTriangleIntersection<double>, RayTriangleIntersection<double>>);
static_assert(std::variant_size_v<RayTriangleIntersection<double>> == 5);
static_assert(!noexcept(intersect(Rayd{}, Triangled{})));
static_assert(!noexcept(intersect(Segmentd{}, Triangled{})));

namespace {

constexpr int kBits = 80;

#ifdef ARNSF_TEST_CONTRACTION_EFFECTIVE
constexpr bool kContracted = true;
#else
constexpr bool kContracted = false;
#endif

template <class T>
inline constexpr T kEps = std::numeric_limits<T>::epsilon();

template <class T>
T pow2(int exponent) {
    return std::scalbn(T{1}, exponent);
}

/// `B_T = 2^(emax − p)` (§8.5.6.3).
template <class T>
int largestExponent() {
    return std::numeric_limits<T>::max_exponent - 1 - std::numeric_limits<T>::digits;
}

/// `η = 2^(emin − p + 5)` (§8.5.6.1).
template <class T>
Rational eta() {
    return Rational{1}.timesPow2(std::numeric_limits<T>::min_exponent - 1 - std::numeric_limits<T>::digits + 5);
}

template <class T>
Ray<T> ray(const Vector3<T>& origin, const Vector3<T>& direction) {
    const std::optional<Ray<T>> result = Ray<T>::tryNormalizing(origin, direction);
    REQUIRE(result);
    return *result;
}

/// The triangle `(0, 0, 0), (1, 0, 0), (0, 1, 0)`.
template <class T>
Triangle<T> unitTriangle() {
    return {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
}

template <class Alternative, class Variant>
Alternative alternative(const Variant& result) {
    CAPTURE(result.index());
    const Alternative* const value = std::get_if<Alternative>(&result);
    REQUIRE(value != nullptr);
    return *value;
}

template <class Alternative, class Variant>
bool is(const Variant& result) {
    return std::holds_alternative<Alternative>(result);
}

// ---------------------------------------------------------------------------------------------
// Exact arithmetic.

struct ExactVector {
    Rational x, y, z;
};

template <class T>
ExactVector exactVector(const Vector3<T>& v) {
    return {exact(v.x), exact(v.y), exact(v.z)};
}

ExactVector difference(const ExactVector& a, const ExactVector& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

Rational dotExact(const ExactVector& a, const ExactVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

ExactVector crossExact(const ExactVector& a, const ExactVector& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

Rational lengthLow(const ExactVector& v) {
    return arnsf_test::sqrtLowerBound(dotExact(v, v), kBits);
}

// ---------------------------------------------------------------------------------------------
// The values of the procedure, recomputed in the specified operation order (inside B_T).

template <class T>
T maxAbs(const Vector3<T>& v) {
    return std::fmax(std::fmax(std::abs(v.x), std::abs(v.y)), std::abs(v.z));
}

template <class T>
int exponentOf(T m) {
    return m == T{0} ? 0 : std::ilogb(m);
}

template <class T>
Vector3<T> scaledBy(const Vector3<T>& v, int e) {
    return {std::scalbn(v.x, e), std::scalbn(v.y, e), std::scalbn(v.z, e)};
}

template <class T>
T dotFl(const Vector3<T>& a, const Vector3<T>& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

template <class T>
Vector3<T> crossFl(const Vector3<T>& a, const Vector3<T>& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

/// The norm under S.
template <class T>
T normFl(const Vector3<T>& v) {
    const int e = exponentOf(maxAbs(v));
    const Vector3<T> s = scaledBy(v, -e);
    return std::scalbn(std::sqrt(dotFl(s, s)), e);
}

/// A ray (`segment` false, `second` the unit direction) or a segment (`second` its end).
template <class T>
struct Query {
    bool segment{};
    Vector3<T> origin{};
    Vector3<T> second{};
};

template <class T>
Query<T> query(const Ray<T>& r) {
    return {false, r.origin(), r.direction()};
}

template <class T>
Query<T> query(const Segment<T>& s) {
    return {true, s.start, s.end};
}

template <class T>
struct Side {
    T height{};     // ĥ_s
    T allowance{};  // A_E · N̂(x − a)_s
    bool vertex{};  // x equals a vertex
    [[nodiscard]] bool certified() const { return std::abs(height) > allowance; }
};

template <class T>
struct Trace {
    bool segment{};
    T s{};                          // ŝ
    std::array<Side<T>, 2> side{};  // the origin; for a segment both endpoints, each in its own group
    std::array<int, 2> sideExponent{};
    std::array<T, 3> edge{};   // T̂ᵢ for ab, bc, ca
    std::array<T, 3> bound{};  // E_T,i
    int j = 0;                 // J = j_w + k + j_d
    T allowanceE{};            // A_E

    [[nodiscard]] T signedEdge(std::size_t i) const { return s > T{0} ? edge[i] : -edge[i]; }

    /// The `t̂` of a segment `TriangleHit` (§8.5.6.8, T5): both heights rescaled to the larger
    /// exponent; the zero tests use the values before rescaling.
    [[nodiscard]] T segmentParameter() const {
        if (side[0].height == T{0}) {
            return T{0};
        }
        if (side[1].height == T{0}) {
            return T{1};
        }
        const int larger = sideExponent[0] < sideExponent[1] ? sideExponent[1] : sideExponent[0];
        const T start = std::scalbn(side[0].height, sideExponent[0] - larger);
        return start / (start - std::scalbn(side[1].height, sideExponent[1] - larger));
    }

    /// The certificate of `NoIntersection` (§8.5.6.9): T5 or T6.
    [[nodiscard]] bool certifiedMiss() const { return certifiedSideMiss() || certifiedEdgeMiss(); }

    [[nodiscard]] bool sideRejects() const {
        if (!segment) {
            return (side[0].height > T{0} && s > T{0}) || (side[0].height < T{0} && s < T{0});
        }
        return (side[0].height > T{0} && side[1].height > T{0}) || (side[0].height < T{0} && side[1].height < T{0});
    }

    [[nodiscard]] bool certifiedSideMiss() const {
        return sideRejects() && side[0].certified() && (!segment || side[1].certified());
    }

    [[nodiscard]] bool certifiedEdgeMiss() const {
        for (std::size_t i = 0; i < 3; ++i) {
            if (signedEdge(i) < -bound[i]) {
                return true;
            }
        }
        return false;
    }

    /// The certificates V and R (ray) or V and S (segment) of `TriangleHit`.
    [[nodiscard]] bool certifiedHit() const {
        if (side[0].vertex || (segment && side[1].vertex)) {
            return true;
        }
        for (std::size_t i = 0; i < 3; ++i) {
            if (!(signedEdge(i) > bound[i])) {
                return false;
            }
        }
        if (!segment) {
            return side[0].certified() && ((side[0].height > T{0}) != (s > T{0}));
        }
        return side[0].certified() && side[1].certified() && ((side[0].height > T{0}) != (side[1].height > T{0}));
    }
};

/// Precondition: the triangle is not degenerate and the inputs are inside B_T.
template <class T>
Trace<T> trace(const Query<T>& q, const Triangle<T>& t) {
    const Vector3<T> e1 = t.b - t.a;
    const Vector3<T> e2 = t.c - t.a;
    const Vector3<T> e3 = t.c - t.b;
    const int k = exponentOf(std::fmax(std::fmax(maxAbs(e1), maxAbs(e2)), maxAbs(e3)));
    const std::array<Vector3<T>, 3> scaledEdge{scaledBy(e1, -k), scaledBy(e2, -k), scaledBy(e3, -k)};
    const Vector3<T> cross = crossFl(scaledEdge[0], scaledEdge[1]);
    const T length = normFl(cross);
    const T longest = std::fmax(std::fmax(dotFl(scaledEdge[0], scaledEdge[0]), dotFl(scaledEdge[1], scaledEdge[1])),
                                dotFl(scaledEdge[2], scaledEdge[2]));
    const Vector3<T> n{cross.x / length, cross.y / length, cross.z / length};

    Trace<T> result;
    result.segment = q.segment;
    result.allowanceE = T{4} * kEps<T> + T{8} * kEps<T> * longest / length;

    const Vector3<T> axis = q.segment ? q.second - q.origin : q.second;
    const int jd = q.segment ? exponentOf(maxAbs(axis)) : 0;
    const Vector3<T> d = scaledBy(axis, -jd);
    const T dLength = q.segment ? std::sqrt(dotFl(d, d)) : T{1};
    result.s = dotFl(n, d);

    const auto isVertex = [&t](const Vector3<T>& x) { return x == t.a || x == t.b || x == t.c; };
    const Vector3<T> q0 = q.origin - t.a;
    const Vector3<T> q1 = q.segment ? q.second - t.a : q0;
    const std::array<Vector3<T>, 2> offsets{q0, q1};
    for (std::size_t i = 0; i < 2; ++i) {
        // ADR-040: each offset is its own S5 group, and N̂ is the scaled norm.
        const int jh = exponentOf(maxAbs(offsets[i]));
        const Vector3<T> offset = scaledBy(offsets[i], -jh);
        result.sideExponent[i] = jh;
        result.side[i].height = dotFl(n, offset);
        result.side[i].allowance = result.allowanceE * normFl(offset);
        result.side[i].vertex = isVertex(i == 0 || !q.segment ? q.origin : q.second);
    }

    const std::array<Vector3<T>, 3> w{t.a - q.origin, t.b - q.origin, t.c - q.origin};
    const int jw = exponentOf(std::fmax(std::fmax(maxAbs(w[0]), maxAbs(w[1])), maxAbs(w[2])));
    const std::array<Vector3<T>, 3> g{scaledEdge[0], scaledEdge[2], scaledEdge[1] * T{-1}};
    const T etaT = std::scalbn(T{1}, std::numeric_limits<T>::min_exponent - 1 - std::numeric_limits<T>::digits + 5);
    for (std::size_t i = 0; i < 3; ++i) {
        const Vector3<T> wi = scaledBy(w[i], -jw);
        result.edge[i] = dotFl(d, crossFl(wi, g[i]));
        result.bound[i] = T{6} * kEps<T> * dLength * normFl(wi) * normFl(g[i]) + etaT;
    }
    result.j = jw + k + jd;
    return result;
}

// ---------------------------------------------------------------------------------------------
// Exact geometry of a query and a triangle.

template <class T>
struct Exact {
    bool segment{};
    ExactVector origin, end, d, normal;  // normal = (b − a) × (c − a), not normalized
    std::array<ExactVector, 3> vertex;

    Exact(const Query<T>& q, const Triangle<T>& t)
        : segment(q.segment),
          origin(exactVector(q.origin)),
          end(exactVector(q.second)),
          d(q.segment ? difference(exactVector(q.second), exactVector(q.origin)) : exactVector(q.second)),
          normal(crossExact(difference(exactVector(t.b), exactVector(t.a)),
                            difference(exactVector(t.c), exactVector(t.a)))),
          vertex{exactVector(t.a), exactVector(t.b), exactVector(t.c)} {}

    /// `C·(x − a)`.
    [[nodiscard]] Rational height(const ExactVector& x) const { return dotExact(normal, difference(x, vertex[0])); }

    [[nodiscard]] Rational s() const { return dotExact(normal, d); }

    /// `Tᵢ = d·(wᵢ × gᵢ)` in world units.
    [[nodiscard]] Rational edgeValue(std::size_t i) const {
        return dotExact(d, crossExact(difference(vertex[i], origin), difference(vertex[(i + 1) % 3], vertex[i])));
    }

    /// Whether the two primitives have a common point. Precondition: not parallel.
    [[nodiscard]] bool intersects() const {
        const int sign = s().sign();
        REQUIRE(sign != 0);
        if (!segment) {
            if (height(origin).sign() * sign > 0) {
                return false;
            }
        } else if (height(origin).sign() * height(end).sign() > 0) {
            return false;
        }
        for (std::size_t i = 0; i < 3; ++i) {
            if (edgeValue(i).sign() * sign < 0) {
                return false;
            }
        }
        return true;
    }

    /// Lemma SC.3: `|h(x)| ≤ 2.01·A_E·‖x − a‖`, multiplied by `‖C‖`.
    [[nodiscard]] bool sideBand(const ExactVector& x, T allowanceE) const {
        return height(x).abs() <= Rational{201} / Rational{100} * exact(allowanceE) *
                                      lengthLow(difference(x, vertex[0])) * lengthLow(normal);
    }

    /// The edge band of §8.5.6.9, multiplied by `|s|·‖gᵢ‖`:
    /// `|Tᵢ| ≤ factor·ε(1 + 12u)·‖d‖·‖o − vᵢ‖·‖gᵢ‖ + 2^(J + shift)·η`. `factor` 12 and `shift` 2 for
    /// T6; 6 and 1 for the fallback of Lemma W.
    [[nodiscard]] bool edgeBand(std::size_t i, int jExponent, int factor = 12, int shift = 2) const {
        const Rational unit = exact(kEps<T>) / Rational{2};
        const Rational relative = Rational{factor} * exact(kEps<T>) * (Rational{1} + Rational{12} * unit) *
                                  lengthLow(d) * lengthLow(difference(vertex[i], origin)) *
                                  lengthLow(difference(vertex[(i + 1) % 3], vertex[i]));
        return edgeValue(i).abs() <= relative + eta<T>().timesPow2(jExponent + shift);
    }
};

/// Exact sum of the weights within the bound of Lemma W, and every weight in [0, 1], not `−0`.
template <class T>
void checkWeights(const Barycentric<T>& w) {
    for (const T weight : {w.u, w.v, w.w}) {
        REQUIRE(weight >= T{0});
        REQUIRE(weight <= T{1});
        REQUIRE_FALSE(std::signbit(weight));
    }
    const Rational u = exact(kEps<T>) / Rational{2};
    const Rational bound =
        Rational{3} * u / (Rational{1} - Rational{4} * u) +
        Rational{3}.timesPow2(std::numeric_limits<T>::min_exponent - 1 - std::numeric_limits<T>::digits);
    REQUIRE((exact(w.u) + exact(w.v) + exact(w.w) - Rational{1}).abs() <= bound);
}

/// As `checkWeights`, but the exact oracle only for sums close to the bound. Two error-free
/// additions give the sum as `high + low1 + low2` exactly, and `(high − 1) + (low1 + low2)` differs
/// from `sum − 1` by far less than 1 % of the bound. Returns false if the weights need the oracle.
template <class T>
bool isClearlyValid(const Barycentric<T>& w) {
    for (const T weight : {w.u, w.v, w.w}) {
        if (!(weight >= T{0} && weight <= T{1}) || std::signbit(weight)) {
            return false;
        }
    }
    const auto error = [](T a, T b, T sum) {
        const T bVirtual = sum - a;
        return (a - (sum - bVirtual)) + (b - bVirtual);
    };
    const T first = w.u + w.v;
    const T high = first + w.w;
    const T rest = (high - T{1}) + (error(w.u, w.v, first) + error(first, w.w, high));
    // 1.4·ε < 0.99·3u/(1 − 4u).
    return high > T(0.5) && std::abs(rest) <= T(1.4) * kEps<T>;
}

/// What a checked result was.
struct Seen {
    int certifiedMiss = 0;
    int uncertifiedMiss = 0;
    int certifiedHit = 0;
    int uncertifiedHit = 0;
    int other = 0;
};

/// Lemma BC for a non-parallel result: a certified decision is exactly right; an uncertified one
/// is within its bands.
template <class T>
void checkDecision(const Query<T>& q, const Triangle<T>& t, const RayTriangleIntersection<T>& result, Seen& seen) {
    if (!is<NoIntersection>(result) && !is<TriangleHit<T>>(result)) {
        ++seen.other;
        return;
    }
    const Trace<T> values = trace(q, t);
    const Exact<T> truth(q, t);
    if (truth.s().sign() == 0) {
        ++seen.other;
        return;
    }
    const bool intersects = truth.intersects();

    if (is<NoIntersection>(result)) {
        if (values.certifiedMiss()) {
            ++seen.certifiedMiss;
            REQUIRE_FALSE(intersects);
            return;
        }
        ++seen.uncertifiedMiss;
        bool band = false;
        if (values.sideRejects()) {
            band = truth.sideBand(truth.origin, values.allowanceE) ||
                   (q.segment && truth.sideBand(truth.end, values.allowanceE));
        } else {
            bool rejected = false;
            band = true;
            for (std::size_t i = 0; i < 3; ++i) {
                if (values.signedEdge(i) < T{0}) {
                    rejected = true;
                    band = band && truth.edgeBand(i, values.j);
                }
            }
            band = band && rejected;
        }
        if (kContracted) {
            // The recomputed values need not be those of the library, so neither the branch nor
            // the rejecting edge is known: some band of a `NoIntersection` decision must hold.
            band = truth.sideBand(truth.origin, values.allowanceE) ||
                   (q.segment && truth.sideBand(truth.end, values.allowanceE));
            for (std::size_t i = 0; i < 3; ++i) {
                band = band || truth.edgeBand(i, values.j);
            }
        }
        REQUIRE(band);
        return;
    }

    const TriangleHit<T> hit = alternative<TriangleHit<T>>(result);
    checkWeights(hit.barycentric);
    REQUIRE(hit.t >= T{0});
    REQUIRE_FALSE(std::signbit(hit.t));
    REQUIRE((!q.segment || hit.t <= T{1}));
    REQUIRE(std::isfinite(hit.t));
    REQUIRE(arnsf::math::isFinite(hit.point));
    if (q.segment && !kContracted) {
        REQUIRE(hit.t == values.segmentParameter());
    }
    if (values.certifiedHit()) {
        ++seen.certifiedHit;
        REQUIRE(intersects);
        return;
    }
    ++seen.uncertifiedHit;
    if (!values.side[0].certified()) {
        REQUIRE(truth.sideBand(truth.origin, values.allowanceE));
    }
    if (q.segment && !values.side[1].certified()) {
        REQUIRE(truth.sideBand(truth.end, values.allowanceE));
    }
    for (std::size_t i = 0; i < 3; ++i) {
        if (!(values.signedEdge(i) > values.bound[i])) {
            REQUIRE(truth.edgeBand(i, values.j));
        }
    }
}

template <class T, class Primitive>
RayTriangleIntersection<T> checked(const Primitive& primitive, const Triangle<T>& t, Seen& seen) {
    const RayTriangleIntersection<T> result = intersect(primitive, t);
    checkDecision(query(primitive), t, result, seen);
    return result;
}

/// A random triangle with shape ratio at least about 0.1.
template <class T>
Triangle<T> randomTriangle(arnsf_test::DeterministicRng& rng, double range) {
    for (;;) {
        const Triangle<T> t{arnsf_test::randomVector<T>(rng, range), arnsf_test::randomVector<T>(rng, range),
                            arnsf_test::randomVector<T>(rng, range)};
        if (!isDegenerate(t, static_cast<T>(0.1))) {
            return t;
        }
    }
}

/// A point of the plane of `t` at or near its edges and vertices: barycentric weights that are
/// exactly or almost on the boundary.
template <class T>
Vector3<T> boundaryPoint(arnsf_test::DeterministicRng& rng, const Triangle<T>& t) {
    const std::uint64_t kind = rng.uniformInt(4);
    T v = static_cast<T>(rng.uniform(0.0, 1.0));
    T w = static_cast<T>(rng.uniform(0.0, 1.0)) * (T{1} - v);
    const T nudge = kEps<T> * static_cast<T>(rng.uniform(-8.0, 8.0));
    if (kind == 0) {
        w = nudge;
    } else if (kind == 1) {
        w = T{1} - v + nudge;
    } else if (kind == 2) {
        v = nudge;
        w = nudge;
    }
    return t.a + (t.b - t.a) * v + (t.c - t.a) * w;
}

template <class T>
auto bitsOf(T value) {
    using Bits = std::conditional_t<std::is_same_v<T, float>, std::uint32_t, std::uint64_t>;
    return std::bit_cast<Bits>(value);
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// Alternatives, hand-computed cases.

TEMPLATE_TEST_CASE("Ray and segment against a triangle: every alternative (VAR, BC-3, BC-4, RT3, BW-1)",
                   "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const Triangle<T> t = unitTriangle<T>();
    const Triangle<T> line{{0, 0, 0}, {1, 1, 1}, {2, 2, 2}};
    Seen seen;

    // TriangleHit, both sides of a double-sided triangle and both windings (BW-1).
    for (const T z : {T{1}, T{-1}}) {
        for (const Triangle<T>& wound : {t, flipped(t)}) {
            const TriangleHit<T> hit =
                alternative<TriangleHit<T>>(checked(ray(V{T(0.25), T(0.5), z}, V{0, 0, -z}), wound, seen));
            REQUIRE(hit.t == T{1});
            REQUIRE(hit.point == V{T(0.25), T(0.5), 0});
            REQUIRE(hit.barycentric.u == T(0.25));
            REQUIRE(hit.barycentric.v == (wound == t ? T(0.25) : T(0.5)));
            REQUIRE(hit.barycentric.w == (wound == t ? T(0.5) : T(0.25)));
        }
    }
    const TriangleHit<T> middle =
        alternative<TriangleHit<T>>(checked(Segment<T>{V{T(0.25), T(0.5), 1}, V{T(0.25), T(0.5), -3}}, t, seen));
    REQUIRE(middle.t == T(0.25));
    REQUIRE(middle.point == V{T(0.25), T(0.5), 0});

    // NoIntersection: pointing away; both endpoints on one side; outside an edge (BC-3).
    REQUIRE(is<NoIntersection>(checked(ray(V{T(0.25), T(0.25), 1}, V{0, 0, 1}), t, seen)));
    REQUIRE(is<NoIntersection>(checked(Segment<T>{V{T(0.25), T(0.25), 1}, V{T(0.25), T(0.25), 2}}, t, seen)));
    Seen outside;
    REQUIRE(is<NoIntersection>(checked(ray(V{2, 2, 1}, V{0, 0, -1}), t, outside)));
    REQUIRE(outside.certifiedMiss == 1);
    REQUIRE(trace(query(ray(V{2, 2, 1}, V{0, 0, -1})), t).certifiedEdgeMiss());

    // BC-4: exactly on an edge, a hit (closed sets) that is not certified.
    Seen edge;
    REQUIRE(is<TriangleHit<T>>(checked(ray(V{T(0.5), 0, 1}, V{0, 0, -1}), t, edge)));
    REQUIRE(edge.uncertifiedHit == 1);

    // DegenerateTriangle, also through the degeneracy tolerance.
    REQUIRE(is<DegenerateTriangle>(intersect(ray(V{0, 0, 1}, V{0, 0, -1}), line)));
    REQUIRE(is<DegenerateTriangle>(intersect(Segment<T>{V{0, 0, 1}, V{0, 0, -1}}, line)));
    REQUIRE(is<DegenerateTriangle>(
        intersect(ray(V{T(0.25), T(0.25), 1}, V{0, 0, -1}), t, IntersectionTolerances<T>{0, T{1}, 0})));

    // RT3: parallel and off the plane.
    REQUIRE(is<ParallelWithinTolerance>(intersect(ray(V{-1, T(0.25), 1}, V{1, 0, 0}), t)));
    REQUIRE(is<ParallelWithinTolerance>(intersect(Segment<T>{V{-1, T(0.25), 1}, V{2, T(0.25), 1}}, t)));

    // Coplanar, inside and outside.
    const CoplanarIntersection<T> across =
        alternative<CoplanarIntersection<T>>(intersect(ray(V{-1, T(0.25), 0}, V{1, 0, 0}), t));
    REQUIRE(std::abs(across.tEnter - T{1}) <= T{4} * kEps<T>);
    REQUIRE(std::abs(across.tExit - T(1.75)) <= T{4} * kEps<T>);
    const CoplanarIntersection<T> part =
        alternative<CoplanarIntersection<T>>(intersect(Segment<T>{V{-1, T(0.25), 0}, V{3, T(0.25), 0}}, t));
    REQUIRE(std::abs(part.tEnter - T(0.25)) <= T{4} * kEps<T>);
    REQUIRE(std::abs(part.tExit - T(0.4375)) <= T{4} * kEps<T>);
    const CoplanarIntersection<T> inside =
        alternative<CoplanarIntersection<T>>(intersect(Segment<T>{V{T(0.125), T(0.25), 0}, V{T(0.5), T(0.25), 0}}, t));
    REQUIRE(inside.tEnter == T{0});
    REQUIRE_FALSE(std::signbit(inside.tEnter));
    REQUIRE(inside.tExit == T{1});
    REQUIRE(is<NoIntersection>(intersect(ray(V{-1, 2, 0}, V{1, 0, 0}), t)));
    REQUIRE(is<NoIntersection>(intersect(ray(V{2, T(0.25), 0}, V{1, 0, 0}), t)));
    REQUIRE(is<NoIntersection>(intersect(Segment<T>{V{-3, T(0.25), 0}, V{-1, T(0.25), 0}}, t)));
}

TEMPLATE_TEST_CASE("Ray and segment against a triangle: caller tolerances", "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const Triangle<T> t = unitTriangle<T>();
    const Ray<T> nearly = ray(V{T(-0.75), T(0.25), static_cast<T>(1e-3)}, V{1, 0, static_cast<T>(-1e-3)});
    const Segment<T> along{V{-1, T(0.25), static_cast<T>(1e-3)}, V{1, T(0.25), 0}};
    const T angular = static_cast<T>(1e-2);

    REQUIRE(is<TriangleHit<T>>(intersect(nearly, t)));
    REQUIRE(is<ParallelWithinTolerance>(intersect(nearly, t, IntersectionTolerances<T>{angular, 0, 0})));
    REQUIRE(is<CoplanarIntersection<T>>(intersect(nearly, t, IntersectionTolerances<T>{angular, 0, angular})));
    REQUIRE(is<ParallelWithinTolerance>(intersect(along, t, IntersectionTolerances<T>{angular, 0, 0})));
    REQUIRE(is<CoplanarIntersection<T>>(intersect(along, t, IntersectionTolerances<T>{angular, 0, angular})));
}

// ---------------------------------------------------------------------------------------------
// Grazing rays and segments (RT1, RT2, ST1, ET-band, ET-cert).

TEST_CASE("A nearly parallel ray and segment with a real hit (RT1, RT2, ST1)", "[geometry][intersection]") {
    using V = Vector3<double>;
    const Triangled t = unitTriangle<double>();
    const double z0 = 1.00025e-3;
    const Rayd grazing = ray(V{-1000, 0.25, z0}, V{1, 0, -1e-6});

    const auto hit = alternative<TriangleHit<double>>(intersect(grazing, t));
    REQUIRE(std::abs(hit.t - 1000.25) <= 1e-6);
    // Estimates for this input: the accuracy of the weights is UNVERIFIED.
    REQUIRE(std::abs(hit.barycentric.u - 0.5) <= 1e-6);
    REQUIRE(std::abs(hit.barycentric.v - 0.25) <= 1e-6);
    REQUIRE(std::abs(hit.barycentric.w - 0.25) <= 1e-6);

    REQUIRE(is<ParallelWithinTolerance>(intersect(grazing, t, IntersectionTolerancesd{1e-5, 0, 0})));

    const auto crossing =
        alternative<TriangleHit<double>>(intersect(Segmentd{V{-1000, 0.25, z0}, V{1000, 0.25, z0 - 2e-3}}, t));
    REQUIRE(std::abs(crossing.t - 0.500125) <= 1e-9);
}

TEMPLATE_TEST_CASE("Grazing rays near an edge are certified or within the band (ET-band)", "[geometry][intersection]",
                   float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const T sine = static_cast<T>(std::is_same_v<T, float> ? 1e-4 : 1e-10);
    arnsf_test::DeterministicRng rng{61};
    Seen seen;
    for (int i = 0; i < 200; ++i) {
        const Triangle<T> t = i % 2 == 0 ? unitTriangle<T>() : randomTriangle<T>(rng, 2.0);
        const std::optional<V> normal = tryNormal(t);
        REQUIRE(normal);
        const std::optional<V> along =
            arnsf::math::tryNormalize(arnsf::math::cross(*normal, arnsf_test::randomUnitVector<T>(rng)));
        REQUIRE(along);
        const V direction = *along + *normal * sine;
        const V target = boundaryPoint(rng, t);
        static_cast<void>(checked(ray(target - direction, direction), t, seen));
    }
    REQUIRE(seen.uncertifiedHit + seen.uncertifiedMiss > 0);
}

TEMPLATE_TEST_CASE("A ray passing clearly outside an edge is certified (ET-cert)", "[geometry][intersection]", float,
                   double) {
    using T = TestType;
    using V = Vector3<T>;
    const Triangle<T> t = unitTriangle<T>();
    // 10^6 times the band 12ε·‖o − v‖/sin θ for sin θ = 1 and ‖o − v‖ about 1.2.
    const T outward = static_cast<T>(1e6 * 12.0 * 1.2) * kEps<T>;
    Seen seen;
    REQUIRE(is<NoIntersection>(checked(ray(V{T(0.5), -outward, 1}, V{0, 0, -1}), t, seen)));
    REQUIRE(seen.certifiedMiss == 1);
}

// ---------------------------------------------------------------------------------------------
// Lemma BC and the certificates on random inputs (BC-5, BC-6, BC-10, rows 29, 32, 32b).

TEMPLATE_TEST_CASE("Decisions near the boundary are certified or within their bands (Lemma BC)",
                   "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    arnsf_test::DeterministicRng rng{20261213};
    Seen rays;
    Seen segments;
    for (int i = 0; i < 300; ++i) {
        const Triangle<T> t = randomTriangle<T>(rng, 3.0);
        const V target = boundaryPoint(rng, t);
        const V direction = arnsf_test::randomUnitVector<T>(rng);
        // Far from the plane, and with the origin or an endpoint almost in it.
        const T reach =
            i % 3 == 0 ? kEps<T> * static_cast<T>(rng.uniform(-8.0, 8.0)) : static_cast<T>(rng.uniform(0.1, 20.0));
        static_cast<void>(checked(ray(target - direction * reach, direction), t, rays));
        const T beyond =
            i % 5 == 0 ? kEps<T> * static_cast<T>(rng.uniform(-8.0, 8.0)) : static_cast<T>(rng.uniform(0.1, 5.0));
        static_cast<void>(checked(Segment<T>{target - direction * reach, target + direction * beyond}, t, segments));
    }
    for (const Seen& seen : {rays, segments}) {
        REQUIRE(seen.certifiedHit > 0);
        REQUIRE(seen.uncertifiedHit > 0);
        REQUIRE(seen.certifiedMiss > 0);
        REQUIRE(seen.uncertifiedMiss > 0);
    }
}

TEMPLATE_TEST_CASE("Segments with a scaled direction and a far start (BC-10)", "[geometry][intersection]", float,
                   double) {
    using T = TestType;
    using V = Vector3<T>;
    arnsf_test::DeterministicRng rng{10};
    Seen seen;
    for (int i = 0; i < 80; ++i) {
        const Triangle<T> t = randomTriangle<T>(rng, 1.0);
        const V target = boundaryPoint(rng, t);
        const V direction = arnsf_test::randomUnitVector<T>(rng);
        const Segment<T> segment{target - direction * T{1000}, target + direction * T{24}};
        static_cast<void>(checked(segment, t, seen));
    }
    REQUIRE(seen.uncertifiedHit + seen.uncertifiedMiss > 0);
}

TEMPLATE_TEST_CASE("Just outside an edge and just above the plane (BC-5, BC-6, BC-9)", "[geometry][intersection]",
                   float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const Triangle<T> t = unitTriangle<T>();
    const T off = static_cast<T>(-1e-17);

    // BC-5 and, scaled by 2^±40, BC-9: the same decision and the same scaled values.
    const Ray<T> outside = ray(V{T(0.5), off, 1}, V{0, 0, -1});
    Seen seen;
    const auto base = checked(outside, t, seen);
    REQUIRE(seen.certifiedMiss + seen.certifiedHit == 0);
    const Trace<T> values = trace(query(outside), t);
    const Segment<T> through{V{T(0.5), off, 1}, V{T(0.5), off, -1}};
    Seen baseSegment;
    const auto baseThrough = checked(through, t, baseSegment);
    const Trace<T> throughValues = trace(query(through), t);
    for (const int exponent : {40, -40}) {
        const T scale = pow2<T>(exponent);
        const Triangle<T> scaledTriangle{t.a * scale, t.b * scale, t.c * scale};
        const Ray<T> scaledRay = ray(outside.origin() * scale, outside.direction());
        const auto result = checked(scaledRay, scaledTriangle, seen);
        REQUIRE(result.index() == base.index());
        const Trace<T> scaledValues = trace(query(scaledRay), scaledTriangle);
        REQUIRE(scaledValues.edge == values.edge);
        REQUIRE(scaledValues.bound == values.bound);
        REQUIRE(scaledValues.certifiedMiss() == values.certifiedMiss());
        REQUIRE(scaledValues.certifiedHit() == values.certifiedHit());
        // The band, proportional to 2^J, scales with the inputs.
        REQUIRE(scaledValues.j == values.j + 2 * exponent);

        const Segment<T> scaledThrough{through.start * scale, through.end * scale};
        REQUIRE(checked(scaledThrough, scaledTriangle, baseSegment).index() == baseThrough.index());
        const Trace<T> scaledThroughValues = trace(query(scaledThrough), scaledTriangle);
        REQUIRE(scaledThroughValues.edge == throughValues.edge);
        REQUIRE(scaledThroughValues.certifiedMiss() == throughValues.certifiedMiss());
        REQUIRE(scaledThroughValues.certifiedHit() == throughValues.certifiedHit());
    }

    // BC-6: the origin barely above the plane, pointing away at 45°.
    const T height = std::is_same_v<T, float> ? static_cast<T>(1e-40) : static_cast<T>(1e-300);
    Seen above;
    REQUIRE(is<NoIntersection>(checked(ray(V{T(0.2), T(0.2), height}, V{1, 0, 1}), t, above)));
    REQUIRE(above.uncertifiedMiss == 1);
}

TEMPLATE_TEST_CASE("Scaled edge values with all exponents different (BC-8)", "[geometry][intersection]", float,
                   double) {
    using T = TestType;
    using V = Vector3<T>;
    arnsf_test::DeterministicRng rng{8};
    for (int i = 0; i < 50; ++i) {
        const bool segment = i % 2 != 0;
        const Triangle<T> unit = randomTriangle<T>(rng, 1.0);
        const Triangle<T> t{unit.a * pow2<T>(-30), unit.b * pow2<T>(-30), unit.c * pow2<T>(-30)};
        const V direction = arnsf_test::randomUnitVector<T>(rng);
        const V target = (t.a + t.b + t.c) * static_cast<T>(1.0 / 3.0);
        const V origin = target - direction * pow2<T>(segment ? 9 : 30);
        const Query<T> q =
            segment ? query(Segment<T>{origin, origin + direction * pow2<T>(10)}) : query(ray(origin, direction));
        const Trace<T> values = trace(q, t);
        const Exact<T> truth(q, t);
        for (std::size_t e = 0; e < 3; ++e) {
            const Rational exactValue = truth.edgeValue(e);
            const Rational computed = exact(values.edge[e]).timesPow2(values.j);
            REQUIRE((computed - exactValue).abs() <= exact(values.bound[e]).timesPow2(values.j));
            if (std::abs(values.edge[e]) > values.bound[e]) {
                REQUIRE(exact(values.edge[e]).sign() == exactValue.sign());
            }
        }
        Seen seen;
        if (segment) {
            static_cast<void>(checked(Segment<T>{origin, origin + direction * pow2<T>(10)}, t, seen));
        } else {
            static_cast<void>(checked(ray(origin, direction), t, seen));
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Vertices, the plane and uncertain sides (Z-1 to Z-5, E-1 to E-6).

TEMPLATE_TEST_CASE("Vertex coincidence certifies (Z-1, Z-2, E-1, S-zero)", "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const Triangle<T> aligned{{1, 2, 3}, {5, 2, 3}, {1, 6, 3}};

    // Z-1 (and the zero group of o − a).
    const Ray<T> fromA = ray(aligned.a, V{T(0.25), T(0.25), 1});
    const auto hit = alternative<TriangleHit<T>>(intersect(fromA, aligned));
    REQUIRE(hit.t == T{0});
    REQUIRE_FALSE(std::signbit(hit.t));
    REQUIRE(hit.point == aligned.a);
    REQUIRE(hit.barycentric.u == T{1});
    Seen seen;
    checkDecision(query(fromA), aligned, intersect(fromA, aligned), seen);
    REQUIRE(seen.certifiedHit == 1);

    // Z-2 and E-1: from another vertex of a tilted triangle, a hit certified by V or an
    // uncertified miss within its band; never a certified miss.
    arnsf_test::DeterministicRng rng{2};
    Seen rays;
    Seen segments;
    for (int i = 0; i < 80; ++i) {
        const Triangle<T> t = randomTriangle<T>(rng, 3.0);
        const V direction = arnsf_test::randomUnitVector<T>(rng);
        static_cast<void>(checked(ray(t.b, direction), t, rays));
        static_cast<void>(checked(Segment<T>{t.b, t.b + direction}, t, segments));
    }
    REQUIRE(rays.certifiedMiss + segments.certifiedMiss == 0);
    REQUIRE(rays.certifiedHit > 0);
    REQUIRE(segments.certifiedHit > 0);
}

TEMPLATE_TEST_CASE("A computed zero height does not certify (Z-3, Z-5, E-2, E-4 to E-6)", "[geometry][intersection]",
                   float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const Triangle<T> t = unitTriangle<T>();
    const V on{T(0.2), T(0.2), 0};

    Seen z3;
    REQUIRE(is<TriangleHit<T>>(checked(ray(on, V{static_cast<T>(0.1), static_cast<T>(0.2), 1}), t, z3)));
    REQUIRE(z3.uncertifiedHit == 1);

    // Z-5: heights of ±1e-20·‖o − a‖, pointing towards the plane.
    for (const T side : {T{1}, T{-1}}) {
        const V origin{T(0.2), T(0.2), side * static_cast<T>(3e-21)};
        Seen z5;
        REQUIRE(is<TriangleHit<T>>(checked(ray(origin, V{0, 0, -side}), t, z5)));
        REQUIRE(z5.uncertifiedHit == 1);
    }

    // E-2: a certified crossing.
    Seen e2;
    REQUIRE(is<TriangleHit<T>>(checked(Segment<T>{V{T(0.2), T(0.2), 1}, V{T(0.2), T(0.3), -1}}, t, e2)));
    REQUIRE(e2.certifiedHit == 1);

    // E-4: both endpoints uncertain, on opposite sides.
    const T h = T{2} * kEps<T>;
    const V point{T(0.25), T(0.25), 0};
    Seen e4;
    REQUIRE(is<TriangleHit<T>>(checked(Segment<T>{V{point.x, point.y, -h}, V{point.x, point.y, h}}, t, e4)));
    REQUIRE(e4.uncertifiedHit == 1);

    // E-5: both uncertain on the same side.
    Seen e5;
    REQUIRE(is<NoIntersection>(checked(Segment<T>{V{point.x, point.y, h}, V{point.x, point.y, T{2} * h}}, t, e5)));
    REQUIRE(e5.uncertifiedMiss == 1);

    // E-6: an endpoint exactly on the plane, not at a vertex.
    Seen e6;
    const auto onPlane = alternative<TriangleHit<T>>(checked(Segment<T>{on, V{on.x, on.y, 1}}, t, e6));
    REQUIRE(onPlane.t == T{0});
    REQUIRE(e6.uncertifiedHit == 1);
}

TEMPLATE_TEST_CASE("Uncertain sides behind the origin and beyond an endpoint (Z-4, E-3)", "[geometry][intersection]",
                   float, double) {
    using T = TestType;
    using V = Vector3<T>;
    // Searched in exact arithmetic: the computed height has not the sign of the exact one.
    arnsf_test::DeterministicRng rng{43};
    int behind = 0;
    int beyond = 0;
    for (int i = 0; i < 20000 && (behind < 5 || beyond < 5); ++i) {
        const Triangle<T> t = randomTriangle<T>(rng, 3.0);
        const std::optional<V> normal = tryNormal(t);
        REQUIRE(normal);
        const V near = t.a + (t.b - t.a) * T(0.3) + (t.c - t.a) * T(0.3);

        // Z-4: the plane is behind the origin (t* < 0), so the exact h·s is positive.
        const Exact<T> at(query(ray(near, *normal)), t);
        const int height = at.height(exactVector(near)).sign();
        if (height != 0 && behind < 5) {
            const Ray<T> away = ray(near, height > 0 ? *normal : -*normal);
            const Trace<T> values = trace(query(away), t);
            if (!values.sideRejects()) {
                Seen seen;
                if (is<TriangleHit<T>>(checked(away, t, seen))) {
                    REQUIRE(seen.uncertifiedHit == 1);
                    ++behind;
                }
            }
        }

        // E-3: the start certified on one side, the end barely on the same side.
        if (height != 0 && beyond < 5) {
            const Segment<T> segment{near + *normal * (height > 0 ? T{1} : T{-1}), near};
            const Exact<T> truth(query(segment), t);
            const Trace<T> values = trace(query(segment), t);
            if (truth.height(truth.origin).sign() == truth.height(truth.end).sign() && !values.sideRejects()) {
                Seen seen;
                if (is<TriangleHit<T>>(checked(segment, t, seen))) {
                    REQUIRE(seen.uncertifiedHit == 1);
                    REQUIRE(truth.sideBand(truth.end, values.allowanceE));
                    ++beyond;
                }
            }
        }
    }
    REQUIRE(behind > 0);
    REQUIRE(beyond > 0);
}

// ---------------------------------------------------------------------------------------------
// Side certificates under underflow (ADR-040; SU-1, SU-3, SU-4 and SU-7 of §8.5.7).

TEMPLATE_TEST_CASE("Segment endpoints of very different size against a triangle (SU-1, SU-3, SU-4)",
                   "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    constexpr bool kSingle = std::is_same_v<T, float>;
    const T u = pow2<T>(kSingle ? -49 : -114);
    const T big = pow2<T>(kSingle ? 100 : 960);
    const V far{0, big / T{2}, -big};
    const Triangle<T> first{{0, 0, 0}, {5, 0, 3}, {0, 1, 0}};
    const Triangle<T> second{{0, 0, 0}, {5, 1, 3}, {-5, 1, -3}};

    // SU-1: the segment crosses the triangle at its start.
    {
        const Segment<T> segment{V{T(500.6) * u, 0, T(300.4) * u}, far};
        REQUIRE(Exact<T>(query(segment), first).intersects());
        Seen seen;
        const auto hit = alternative<TriangleHit<T>>(checked(segment, first, seen));
        REQUIRE(hit.t == T{0});
    }
    // SU-3: a start just below the unit triangle and a far end: disjoint, and certified so.
    {
        const Segment<T> segment{V{0, 0, -pow2<T>(kSingle ? -100 : -1000)}, V{-big, -big, -big}};
        const Triangle<T> t = unitTriangle<T>();
        REQUIRE_FALSE(Exact<T>(query(segment), t).intersects());
        Seen seen;
        REQUIRE(is<NoIntersection>(checked(segment, t, seen)));
        REQUIRE(trace(query(segment), t).certifiedSideMiss());
        REQUIRE(seen.certifiedMiss == 1);
    }
    // SU-4: disjoint; certificate S must not hold.
    {
        const Segment<T> segment{V{T(109.45) * u, T(0.25), T(65.55) * u}, far};
        REQUIRE_FALSE(Exact<T>(query(segment), second).intersects());
        Seen seen;
        REQUIRE(is<NoIntersection>(checked(segment, second, seen)));
        REQUIRE_FALSE(trace(query(segment), second).certifiedHit());
    }
}

TEMPLATE_TEST_CASE("An exactly on-plane start at the underflow threshold of the norm is not certified (SU-7)",
                   "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    constexpr bool kSingle = std::is_same_v<T, float>;
    const Triangle<T> t{{0, 0, 0}, {3, 0, 1}, {0, 7, 1}};
    const T scale = pow2<T>(kSingle ? -79 : -542);
    const V start = kSingle ? V{15, 7, 6} * scale : V{3, 21, 4} * scale;
    const Segment<T> segment{start, V{0, 0, 1}};

    const Exact<T> truth(query(segment), t);
    REQUIRE(truth.height(truth.origin).sign() == 0);
    REQUIRE(truth.intersects());
    // This guards the start's own group: in a group of its own the start is scaled up before any
    // square is taken, so the underflow of an unscaled norm cannot arise here.
    REQUIRE_FALSE(trace(query(segment), t).side[0].certified());
    // Either result is allowed; a miss must be uncertified and within its band.
    Seen seen;
    (void)checked(segment, t, seen);
    REQUIRE(seen.certifiedMiss == 0);
    REQUIRE(seen.uncertifiedMiss + seen.uncertifiedHit == 1);
}

// ---------------------------------------------------------------------------------------------
// The zero-length segment (ZT1 to ZT5, ADR-039).

TEMPLATE_TEST_CASE("A zero-length segment against a triangle (ZT1)", "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const Triangle<T> t = unitTriangle<T>();
    const auto point = [](const V& x) { return Segment<T>{x, x}; };

    REQUIRE(is<NoIntersection>(intersect(point(V{T(0.25), T(0.25), 1}), t)));
    REQUIRE(is<NoIntersection>(intersect(point(V{2, 2, 0}), t)));
    REQUIRE(is<DegenerateTriangle>(intersect(point(V{1, 1, 1}), Triangle<T>{{1, 1, 1}, {1, 1, 1}, {1, 1, 1}})));
    // Inside, on an edge and at a vertex, and within the distance tolerance.
    for (const V& x : {V{T(0.25), T(0.25), 0}, V{T(0.5), 0, 0}, V{0, 1, 0}, V{0, 0, 0}}) {
        const auto inside = alternative<CoplanarIntersection<T>>(intersect(point(x), t));
        REQUIRE(inside.tEnter == T{0});
        REQUIRE(inside.tExit == T{1});
    }
    REQUIRE(is<CoplanarIntersection<T>>(
        intersect(point(V{T(0.25), T(0.25), 1}), t, IntersectionTolerances<T>{0, 0, T{2}})));
}

TEMPLATE_TEST_CASE("A zero-length segment far from a tiny triangle (ZT2 to ZT5)", "[geometry][intersection]", float,
                   double) {
    using T = TestType;
    using V = Vector3<T>;
    constexpr bool kSingle = std::is_same_v<T, float>;
    const T leg = pow2<T>(kSingle ? -60 : -500);
    const T far = pow2<T>(kSingle ? 90 : 900);
    const T nearer = pow2<T>(kSingle ? 70 : 530);
    const Triangle<T> t{{0, 0, 0}, {leg, 0, 0}, {0, leg, 0}};
    const auto at = [&t](const V& x, T tolerance) {
        return intersect(Segment<T>{x, x}, t, IntersectionTolerances<T>{0, 0, tolerance});
    };
    const T quarter = leg / T{4};

    REQUIRE(is<NoIntersection>(at(V{far, far, 0}, T{0})));  // ZT2
    for (const T height : {far, nearer}) {                  // ZT3, ZT4
        const auto inside = alternative<CoplanarIntersection<T>>(at(V{quarter, quarter, height}, T{2} * height));
        REQUIRE(inside.tEnter == T{0});
        REQUIRE(inside.tExit == T{1});
    }
    REQUIRE(is<NoIntersection>(at(V{leg, leg, nearer}, T{2} * nearer)));  // ZT5

    // The values behind those verdicts: f̂ᵢ with the edges scaled by the DEG exponent and x − vᵢ
    // by its own.
    const auto values = [&t, leg](const V& x) {
        const int k = exponentOf(leg);
        const std::array<V, 3> g{scaledBy(t.b - t.a, -k), scaledBy(t.c - t.b, -k), scaledBy(t.a - t.c, -k)};
        const std::array<V, 3> r{x - t.a, x - t.b, x - t.c};
        const int j = exponentOf(std::fmax(std::fmax(maxAbs(r[0]), maxAbs(r[1])), maxAbs(r[2])));
        std::array<T, 3> f{};
        for (std::size_t i = 0; i < 3; ++i) {
            f[i] = dotFl(V{0, 0, 1}, crossFl(g[i], scaledBy(r[i], -j)));
        }
        return f;
    };
    for (const T f : values(V{quarter, quarter, far})) {
        REQUIRE(f == T{0});  // ZT3: finiteness only.
    }
    for (const T f : values(V{quarter, quarter, nearer})) {
        REQUIRE(f > T{0});  // ZT4: the in-plane components survive as subnormals.
    }
    const std::array<T, 3> zt5 = values(V{leg, leg, nearer});
    REQUIRE(zt5[0] > T{0});
    REQUIRE(zt5[1] < T{0});  // The edge b → c only, far below E_f,i: uncertified.
    REQUIRE(zt5[2] > T{0});
    REQUIRE(std::abs(zt5[1]) < kEps<T>);
}

// ---------------------------------------------------------------------------------------------
// Weights (BW-2, BW-3).

TEMPLATE_TEST_CASE("Weights of random hits (BW-2)", "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    arnsf_test::DeterministicRng rng{2026};
    constexpr int kHits = 500000;  // of each kind, 10^6 per scalar type
    int rayHits = 0;
    int segmentHits = 0;
    int invalid = 0;
    const auto check = [&invalid](const Barycentric<T>& w) {
        if (!isClearlyValid(w)) {
            ++invalid;
            checkWeights(w);
        }
    };
    Triangle<T> t = randomTriangle<T>(rng, 3.0);
    for (int i = 0; rayHits < kHits || segmentHits < kHits; ++i) {
        if (i >= 2 * kHits) {
            break;
        }
        if (i % 64 == 0) {
            t = randomTriangle<T>(rng, 3.0);
        }
        const T v = static_cast<T>(rng.uniform(0.01, 0.98));
        const T w = static_cast<T>(rng.uniform(0.005, 0.99)) * (T{1} - v);
        const V target = t.a + (t.b - t.a) * v + (t.c - t.a) * w;
        const V offset = arnsf_test::randomVector<T>(rng, 4.0);
        const std::optional<Ray<T>> aimed = Ray<T>::tryNormalizing(target - offset, offset);
        if (!aimed) {
            continue;
        }
        const auto fromRay = intersect(*aimed, t);
        if (const auto* const hit = std::get_if<TriangleHit<T>>(&fromRay)) {
            rayHits += rayHits < kHits ? 1 : 0;
            check(hit->barycentric);
        }
        const auto fromSegment = intersect(Segment<T>{target - offset, target + offset}, t);
        if (const auto* const hit = std::get_if<TriangleHit<T>>(&fromSegment)) {
            segmentHits += segmentHits < kHits ? 1 : 0;
            check(hit->barycentric);
        }
    }
    CAPTURE(invalid);
    REQUIRE(rayHits == kHits);
    REQUIRE(segmentHits == kHits);
}

TEMPLATE_TEST_CASE("The fallback weights (BW-3)", "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const Barycentric<T> none = arnsf::geometry::detail::hitWeights(T{0}, T{0}, T{0});
    const T third = T{1} / T{3};
    REQUIRE(none.u == third);
    REQUIRE(none.v == third);
    REQUIRE(none.w == third);
    REQUIRE((exact(none.u) + exact(none.v) + exact(none.w) - Rational{1}).abs() <= exact(kEps<T>) / Rational{4});

    // A tiny triangle and a very distant ray perpendicular to it: w_{i,s} loses the offsets, every
    // edge value is zero. The point is far outside the triangle, within the band.
    constexpr bool kSingle = std::is_same_v<T, float>;
    const T leg = pow2<T>(kSingle ? -100 : -600);
    const T distance = pow2<T>(kSingle ? 100 : 600);
    const Triangle<T> t{{0, 0, 0}, {0, leg, 0}, {0, 0, leg}};
    const Ray<T> grazing = ray(V{-distance, T{100} * leg, T{100} * leg}, V{1, 0, 0});
    const auto hit = alternative<TriangleHit<T>>(intersect(grazing, t));
    REQUIRE(hit.barycentric.u == third);
    REQUIRE(hit.barycentric.v == third);
    REQUIRE(hit.barycentric.w == third);
    const Trace<T> values = trace(query(grazing), t);
    REQUIRE_FALSE(values.certifiedHit());
    const Exact<T> truth(query(grazing), t);
    for (std::size_t i = 0; i < 3; ++i) {
        REQUIRE(values.edge[i] == T{0});
        REQUIRE(truth.edgeBand(i, values.j, 6, 1));
    }
}

// ---------------------------------------------------------------------------------------------
// Range and scaling (BT1 to BT3, PS-7, UF1, S-sub, Orient, B_T).

TEMPLATE_TEST_CASE("Large coordinates stay finite (BT1, BT2)", "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const int top = largestExponent<T>();
    const T big = pow2<T>(top);
    const T half = pow2<T>(top - 1);
    const T side = pow2<T>(top - (std::is_same_v<T, float> ? 10 : 40));

    // BT1.
    const Triangle<T> t{{half, -half, half}, {half + side, -half, half}, {half, -half + side, half}};
    const V inner{half + side / T{4}, -half + side / T{4}, half};
    Seen seen;
    const auto straight = alternative<TriangleHit<T>>(checked(ray(V{inner.x, inner.y, -big}, V{0, 0, 1}), t, seen));
    REQUIRE(std::isfinite(straight.t));
    REQUIRE(arnsf::math::isFinite(straight.point));
    const V corner{-big, -big, -big};
    const auto slanted = checked(ray(corner, inner - corner), t, seen);
    REQUIRE((is<TriangleHit<T>>(slanted) || is<NoIntersection>(slanted)));

    // BT2: a segment of length about 3.4·B_T.
    const T quarter = pow2<T>(top - 2);
    const Triangle<T> middle{{quarter, 0, 0}, {0, quarter, 0}, {-quarter, -quarter, 0}};
    const auto across =
        alternative<TriangleHit<T>>(checked(Segment<T>{V{-big, -big, -big}, V{big, big, big}}, middle, seen));
    REQUIRE(across.t == T(0.5));
    REQUIRE(arnsf::math::isFinite(across.point));
    REQUIRE(is<NoIntersection>(checked(Segment<T>{V{-big, big, -big}, V{-big / T{2}, big, big}}, middle, seen)));
}

TEMPLATE_TEST_CASE("Coplanar rays at the ends of the range (BT3, PS-7)", "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;

    // BT3: near B_T and nearly parallel to one edge.
    const T big = pow2<T>(largestExponent<T>());
    const T half = big / T{2};
    const Triangle<T> t{{half, half, 0}, {big, half, 0}, {half, big, 0}};
    for (const T slope : {T{0}, kEps<T>, T{4} * kEps<T>, -kEps<T>}) {
        const Ray<T> along = ray(V{-big, half + big / T{8}, 0}, V{1, slope, 0});
        const auto result = intersect(along, t);
        if (const auto* const interval = std::get_if<CoplanarIntersection<T>>(&result)) {
            REQUIRE(std::isfinite(interval->tExit));
            REQUIRE(interval->tEnter >= T{0});
            REQUIRE(interval->tEnter <= interval->tExit);
            // T_max, recomputed: (‖o − a‖ + the longer of ‖b − a‖, ‖c − a‖)·(1 + 8ε).
            const T limit = (normFl(along.origin() - t.a) + std::fmax(normFl(t.b - t.a), normFl(t.c - t.a))) *
                            (T{1} + T{8} * kEps<T>);
            REQUIRE(interval->tExit <= limit);
        } else {
            REQUIRE(is<NoIntersection>(result));
        }
    }

    // PS-7: a tiny triangle far from the origin of the ray; T_max must be a length.
    const T side = pow2<T>(-40);
    const T far = pow2<T>(40);
    const Triangle<T> tiny{{0, 0, 0}, {side, 0, 0}, {0, side, 0}};
    const auto interval =
        alternative<CoplanarIntersection<T>>(intersect(ray(V{-far, side / T{4}, 0}, V{1, 0, 0}), tiny));
    REQUIRE(std::abs(interval.tEnter - far) <= T{4} * kEps<T> * far);
    REQUIRE(std::abs(interval.tExit - far) <= T{4} * kEps<T> * far);
    REQUIRE(interval.tEnter <= interval.tExit);

    // The farthest point is c while the edges b − a and c − b are short: the upper limit must
    // cover c − a.
    const Triangle<T> wide{{0, 0, 0}, {5, 1, 0}, {10, 0, 0}};
    const auto whole = alternative<CoplanarIntersection<T>>(intersect(ray(V{-100, 0, 0}, V{1, 0, 0}), wide));
    REQUIRE(std::abs(whole.tEnter - T{100}) <= T{512} * kEps<T>);
    REQUIRE(std::abs(whole.tExit - T{110}) <= T{512} * kEps<T>);
}

TEMPLATE_TEST_CASE("A subnormal-sized triangle is hit (UF1, S-sub)", "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const T side = pow2<T>(std::numeric_limits<T>::min_exponent);  // 2^(emin + 1)
    const Triangle<T> t{{0, 0, 0}, {side, 0, 0}, {0, side, 0}};
    REQUIRE_FALSE(isDegenerate(t));
    const V centroid{side / T{4}, side / T{4}, 0};

    for (const T height : {T{1}, side}) {
        const Vector3<T> above{centroid.x, centroid.y, height};
        const auto fromRay = alternative<TriangleHit<T>>(intersect(ray(above, V{0, 0, -1}), t));
        REQUIRE(fromRay.t == height);
        REQUIRE(fromRay.point == centroid);
        REQUIRE(fromRay.barycentric.v == T(0.25));
        REQUIRE(fromRay.barycentric.w == T(0.25));
        const auto fromSegment =
            alternative<TriangleHit<T>>(intersect(Segment<T>{above, V{centroid.x, centroid.y, -height}}, t));
        REQUIRE(fromSegment.t == T(0.5));
    }
}

TEMPLATE_TEST_CASE("The orientation of a sliver in the coplanar case (Orient)", "[geometry][intersection]", float,
                   double) {
    using T = TestType;
    using V = Vector3<T>;
    // Shape ratio just above the degeneracy threshold 4ε; each coordinate plane, both windings.
    const T h = T{5} * kEps<T>;
    for (int axis = 0; axis < 3; ++axis) {
        const auto place = [axis](T x, T y) { return axis == 0 ? V{0, x, y} : (axis == 1 ? V{y, 0, x} : V{x, y, 0}); };
        const Triangle<T> sliver{place(0, 0), place(1, 0), place(T(0.5), h)};
        REQUIRE_FALSE(isDegenerate(sliver));
        for (const Triangle<T>& t : {sliver, flipped(sliver)}) {
            const Ray<T> along = ray(place(-1, h / T{4}), place(1, 0));
            const auto interval = alternative<CoplanarIntersection<T>>(intersect(along, t));
            // An estimate: the accuracy of the interval is CONDITIONAL.
            REQUIRE(std::abs(interval.tEnter - T(1.125)) <= T{16} * kEps<T>);
            REQUIRE(std::abs(interval.tExit - T(1.875)) <= T{16} * kEps<T>);
            REQUIRE(is<NoIntersection>(intersect(ray(place(-1, T{2} * h), place(1, 0)), t)));
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Properties.

TEMPLATE_TEST_CASE("Triangle intersections: rigid motion and winding", "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    arnsf_test::DeterministicRng rng{44};
    for (int i = 0; i < 200; ++i) {
        // Well inside the triangle and crossing at a clear angle: far from every band.
        const Triangle<T> t = randomTriangle<T>(rng, 3.0);
        const std::optional<V> normal = tryNormal(t);
        REQUIRE(normal);
        const V target = (t.a + t.b + t.c) * static_cast<T>(1.0 / 3.0);
        const V direction = *normal + arnsf_test::randomUnitVector<T>(rng) * T(0.5);
        const Segment<T> segment{target - direction, target + direction};
        const auto hit = alternative<TriangleHit<T>>(intersect(segment, t));

        const auto reversed = alternative<TriangleHit<T>>(intersect(segment, flipped(t)));
        // Estimates for these inputs: the accuracy of the weights is UNVERIFIED.
        const T tolerance = T{512} * kEps<T>;
        REQUIRE(std::abs(reversed.barycentric.u - hit.barycentric.u) <= tolerance);
        REQUIRE(std::abs(reversed.barycentric.v - hit.barycentric.w) <= tolerance);
        REQUIRE(std::abs(reversed.barycentric.w - hit.barycentric.v) <= tolerance);

        const arnsf::math::Transform<T> motion{arnsf_test::randomUnitQuaternion<T>(rng),
                                               arnsf_test::randomVector<T>(rng, 5.0)};
        const auto moved = alternative<TriangleHit<T>>(intersect(transformed(motion, segment), transformed(motion, t)));
        REQUIRE(std::abs(moved.t - hit.t) <= tolerance);
        REQUIRE(std::abs(moved.barycentric.u - hit.barycentric.u) <= tolerance);
        REQUIRE(std::abs(moved.barycentric.v - hit.barycentric.v) <= tolerance);
    }
}

TEMPLATE_TEST_CASE("Triangle intersections are deterministic", "[geometry][intersection]", float, double) {
    using T = TestType;
    using V = Vector3<T>;
    const Triangle<T> t{{T(0.1), T(0.2), T(0.3)}, {T(1.7), T(0.4), T(-0.2)}, {T(0.3), T(1.9), T(0.6)}};
    const Ray<T> r = ray(V{T(0.5), T(0.5), 3}, V{T(0.05), T(0.1), -1});
    const auto first = alternative<TriangleHit<T>>(intersect(r, t));
    const auto second = alternative<TriangleHit<T>>(intersect(r, t));
    REQUIRE(bitsOf(first.t) == bitsOf(second.t));
    REQUIRE(bitsOf(first.point.x) == bitsOf(second.point.x));
    REQUIRE(bitsOf(first.barycentric.u) == bitsOf(second.barycentric.u));
    REQUIRE(bitsOf(first.barycentric.v) == bitsOf(second.barycentric.v));
    REQUIRE(bitsOf(first.barycentric.w) == bitsOf(second.barycentric.w));
}

#if ARNSF_ASSERT_LEVEL < 1

// §8.5.6.0: without assertions non-finite input gives an unspecified result, never undefined
// behaviour (which only a UBSan build at this level could detect here).
TEMPLATE_TEST_CASE("Triangle intersections: non-finite input without assertions", "[geometry][intersection]", float,
                   double) {
    using T = TestType;
    for (const T bad : {std::numeric_limits<T>::quiet_NaN(), std::numeric_limits<T>::infinity()}) {
        for (int slot = 0; slot < 15; ++slot) {
            Triangle<T> t = unitTriangle<T>();
            Segment<T> s{{T{1}, T{1}, T{1}}, {T{0}, T{0}, T{-1}}};
            Vector3<T>& v = slot < 3 ? t.a : slot < 6 ? t.b : slot < 9 ? t.c : slot < 12 ? s.start : s.end;
            (slot % 3 == 0 ? v.x : slot % 3 == 1 ? v.y : v.z) = bad;
            (void)intersect(s, t);
            (void)intersect(Ray<T>{}, t);
        }
    }
}

#endif
