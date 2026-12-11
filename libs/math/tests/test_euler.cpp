// SPDX-License-Identifier: Apache-2.0
//
// Euler-angle conversions (TECHNICAL_SPECIFICATION §8.4.5, §8.4.6, §8.4.7; MC-5, MC-6, MC-7).
//
// Accuracy is UNVERIFIED (ADR-035): every tolerance below is a justified check, not a
// guarantee. The expected values do not use the library's order tables: the 24 orders are
// listed here independently, with their axis letters as strings, and the expected rotations
// are built from `fromAxisAngle` quaternions and from explicit elementary matrices.

#include <arnsf/math/euler.hpp>
#include <arnsf/math/matrix3.hpp>
#include <arnsf/math/quaternion.hpp>
#include <arnsf/math/vector3.hpp>

#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numbers>
#include <string>
#include <type_traits>
#include <vector>

using namespace arnsf::math;
using arnsf_test::epsilons;

namespace {

// ---- Independent description of the 24 orders ------------------------------------------------

struct OrderCase {
    EulerOrder order;
    const char* sequence;  // letters in order of application
    bool intrinsic;
};

constexpr OrderCase kOrders[] = {
    {EulerOrder::IntrinsicXYZ, "XYZ", true},  {EulerOrder::IntrinsicXZY, "XZY", true},
    {EulerOrder::IntrinsicYXZ, "YXZ", true},  {EulerOrder::IntrinsicYZX, "YZX", true},
    {EulerOrder::IntrinsicZXY, "ZXY", true},  {EulerOrder::IntrinsicZYX, "ZYX", true},
    {EulerOrder::IntrinsicXYX, "XYX", true},  {EulerOrder::IntrinsicXZX, "XZX", true},
    {EulerOrder::IntrinsicYXY, "YXY", true},  {EulerOrder::IntrinsicYZY, "YZY", true},
    {EulerOrder::IntrinsicZXZ, "ZXZ", true},  {EulerOrder::IntrinsicZYZ, "ZYZ", true},
    {EulerOrder::ExtrinsicXYZ, "XYZ", false}, {EulerOrder::ExtrinsicXZY, "XZY", false},
    {EulerOrder::ExtrinsicYXZ, "YXZ", false}, {EulerOrder::ExtrinsicYZX, "YZX", false},
    {EulerOrder::ExtrinsicZXY, "ZXY", false}, {EulerOrder::ExtrinsicZYX, "ZYX", false},
    {EulerOrder::ExtrinsicXYX, "XYX", false}, {EulerOrder::ExtrinsicXZX, "XZX", false},
    {EulerOrder::ExtrinsicYXY, "YXY", false}, {EulerOrder::ExtrinsicYZY, "YZY", false},
    {EulerOrder::ExtrinsicZXZ, "ZXZ", false}, {EulerOrder::ExtrinsicZYZ, "ZYZ", false},
};
static_assert(sizeof(kOrders) / sizeof(kOrders[0]) == 24);
// The listing above follows the enumerator order of the specification (§8.4.5).
static_assert(static_cast<int>(EulerOrder::IntrinsicXYZ) == 0 && static_cast<int>(EulerOrder::IntrinsicZYZ) == 11 &&
              static_cast<int>(EulerOrder::ExtrinsicXYZ) == 12 && static_cast<int>(EulerOrder::ExtrinsicZYZ) == 23);
static_assert(std::is_same_v<std::underlying_type_t<EulerOrder>, std::uint8_t>);

bool isProper(const OrderCase& c) {
    return c.sequence[0] == c.sequence[2];
}

std::string describe(const OrderCase& c) {
    return std::string(c.intrinsic ? "Intrinsic" : "Extrinsic") + c.sequence;
}

const OrderCase& findOrder(bool intrinsic, const std::string& sequence) {
    const OrderCase* found = nullptr;
    for (const auto& c : kOrders) {
        if (c.intrinsic == intrinsic && sequence == c.sequence) {
            found = &c;
        }
    }
    REQUIRE(found != nullptr);
    return *found;
}

template <class T>
Vector3<T> axisOf(char letter) {
    return letter == 'X' ? Vector3<T>::unitX() : (letter == 'Y' ? Vector3<T>::unitY() : Vector3<T>::unitZ());
}

/// Explicit product of three `fromAxisAngle` quaternions, written from the specification:
/// intrinsic `(qA ⊗ qB) ⊗ qC`, extrinsic `(qC ⊗ qB) ⊗ qA`.
template <class T>
Quaternion<T> expectedQuaternion(const OrderCase& c, const EulerAngles<T>& e) {
    const auto qa = Quaternion<T>::fromAxisAngle(axisOf<T>(c.sequence[0]), e.first);
    const auto qb = Quaternion<T>::fromAxisAngle(axisOf<T>(c.sequence[1]), e.second);
    const auto qc = Quaternion<T>::fromAxisAngle(axisOf<T>(c.sequence[2]), e.third);
    return c.intrinsic ? (qa * qb) * qc : (qc * qb) * qa;
}

/// Elementary active right-handed rotation matrix about the axis `letter`.
template <class T>
Matrix3<T> elementary(char letter, T angle) {
    const T c = std::cos(angle);
    const T s = std::sin(angle);
    const T one{1};
    const T zero{0};
    using V = Vector3<T>;
    if (letter == 'X') {
        return Matrix3<T>::fromRows(V{one, zero, zero}, V{zero, c, -s}, V{zero, s, c});
    }
    if (letter == 'Y') {
        return Matrix3<T>::fromRows(V{c, zero, s}, V{zero, one, zero}, V{-s, zero, c});
    }
    return Matrix3<T>::fromRows(V{c, -s, zero}, V{s, c, zero}, V{zero, zero, one});
}

/// §8.4.5: intrinsic `R_A(α)·R_B(β)·R_C(γ)`, extrinsic `R_C(γ)·R_B(β)·R_A(α)`.
template <class T>
Matrix3<T> expectedMatrix(const OrderCase& c, const EulerAngles<T>& e) {
    const auto ra = elementary<T>(c.sequence[0], e.first);
    const auto rb = elementary<T>(c.sequence[1], e.second);
    const auto rc = elementary<T>(c.sequence[2], e.third);
    return c.intrinsic ? ra * rb * rc : rc * rb * ra;
}

template <class T>
bool isSameSnapped(const OrderCase& c, T second, bool upper) {
    constexpr T pi = std::numbers::pi_v<T>;
    if (isProper(c)) {
        return second == (upper ? pi : T{0});
    }
    return second == (upper ? pi / T{2} : -pi / T{2});
}

/// Sampler using only `+ − ×` and `sqrt`: rejection sampling in the 4-ball, then normalization
/// (TECHNICAL_SPECIFICATION §10.5), so inputs are identical on every platform.
template <class T>
Quaternion<T> randomRotation(arnsf_test::DeterministicRng& rng) {
    for (;;) {
        const double x = rng.uniform(-1.0, 1.0);
        const double y = rng.uniform(-1.0, 1.0);
        const double z = rng.uniform(-1.0, 1.0);
        const double w = rng.uniform(-1.0, 1.0);
        const double r2 = x * x + y * y + z * z + w * w;
        if (r2 > 0.01 && r2 <= 1.0) {
            return normalize(
                Quaternion<T>::fromXYZW(static_cast<T>(x), static_cast<T>(y), static_cast<T>(z), static_cast<T>(w)));
        }
    }
}

/// `|a − b|` as an angle difference modulo `2π`.
template <class T>
T wrappedDifference(T a, T b) {
    constexpr T pi = std::numbers::pi_v<T>;
    const T d = std::abs(a - b);
    return std::min(d, T{2} * pi - d);
}

template <class T>
void checkRanges(const OrderCase& c, const EulerAngles<T>& e) {
    constexpr T pi = std::numbers::pi_v<T>;
    INFO(describe(c) << " angles " << e.first << ", " << e.second << ", " << e.third);
    REQUIRE(e.first > -pi);
    REQUIRE(e.first <= pi);
    REQUIRE(e.third > -pi);
    REQUIRE(e.third <= pi);
    if (isProper(c)) {
        REQUIRE(e.second >= T{0});
        REQUIRE(e.second <= pi);
    } else {
        REQUIRE(e.second >= -pi / T{2});
        REQUIRE(e.second <= pi / T{2});
    }
}

}  // namespace

static_assert(std::is_aggregate_v<EulerAnglesd> && std::is_trivially_copyable_v<EulerAnglesd>);
static_assert(sizeof(EulerAnglesf) == 3 * sizeof(float) && sizeof(EulerAnglesd) == 3 * sizeof(double));
static_assert(EulerAnglesd{}.first == 0.0 && EulerAnglesd{1.0, 2.0, 3.0}.third == 3.0);

TEST_CASE("EulerAngles: exact operator==, order of members", "[euler]") {
    const EulerAnglesd a{1.0, 2.0, 3.0};
    REQUIRE(a == EulerAnglesd{1.0, 2.0, 3.0});
    REQUIRE(a != EulerAnglesd{1.0, 2.0, 3.5});
    REQUIRE(EulerAnglesd{-0.0, 0.0, 0.0} == EulerAnglesd{0.0, -0.0, 0.0});
}

// ---- Construction ---------------------------------------------------------------------------

TEMPLATE_TEST_CASE("quaternionFromEuler: all 24 orders equal the explicit product of three axis-angle quaternions",
                   "[euler]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(2024U);
    for (const auto& c : kOrders) {
        INFO(describe(c));
        for (int i = 0; i < 50; ++i) {
            const EulerAngles<T> e{static_cast<T>(rng.uniform(-4.0, 4.0)), static_cast<T>(rng.uniform(-4.0, 4.0)),
                                   static_cast<T>(rng.uniform(-4.0, 4.0))};
            const Quaternion<T> q = quaternionFromEuler(c.order, e);
            const Quaternion<T> expected = expectedQuaternion(c, e);
            // Same operations in the same order, so equality is expected up to a few ulps; 4 eps abs
            // covers the product of three unit quaternions (components of magnitude <= 1).
            REQUIRE(approxEqual(q.x, expected.x, epsilons(T{4}), T{0}));
            REQUIRE(approxEqual(q.y, expected.y, epsilons(T{4}), T{0}));
            REQUIRE(approxEqual(q.z, expected.z, epsilons(T{4}), T{0}));
            REQUIRE(approxEqual(q.w, expected.w, epsilons(T{4}), T{0}));
            // Not sign-canonicalized or renormalized by contract; it is unit within rounding.
            REQUIRE(isUnit(q));
        }
    }
}

TEMPLATE_TEST_CASE("quaternionFromEuler: rotation matrix equals the explicit product of elementary matrices",
                   "[euler]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(7U);
    for (const auto& c : kOrders) {
        INFO(describe(c));
        for (int i = 0; i < 25; ++i) {
            const EulerAngles<T> e{static_cast<T>(rng.uniform(-3.0, 3.0)), static_cast<T>(rng.uniform(-3.0, 3.0)),
                                   static_cast<T>(rng.uniform(-3.0, 3.0))};
            const Matrix3<T> r = toRotationMatrix(quaternionFromEuler(c.order, e));
            const Matrix3<T> expected = expectedMatrix(c, e);
            // Independent paths (half-angle quaternion versus full-angle matrices): a few roundings per
            // entry of magnitude <= 1; 16 eps absolute.
            REQUIRE(approxEqual(r, expected, epsilons(T{16}), T{0}));
        }
    }
}

TEMPLATE_TEST_CASE("quaternionFromEuler: hand-computed matrices distinguish intrinsic from extrinsic", "[euler]",
                   float, double) {
    using T = TestType;
    constexpr T halfPi = std::numbers::pi_v<T> / T{2};
    using V = Vector3<T>;
    // Rx(90°) has rows [1 0 0; 0 0 -1; 0 1 0] and Ry(90°) has rows [0 0 1; 0 1 0; -1 0 0].
    // Intrinsic XYZ (90°, 90°, 0) = Rx·Ry = [0 0 1; 1 0 0; 0 1 0] (computed by hand).
    // Extrinsic XYZ (90°, 90°, 0) = Ry·Rx = [0 1 0; 0 0 -1; -1 0 0] (computed by hand).
    const auto intrinsic = Matrix3<T>::fromRows(V{T{0}, T{0}, T{1}}, V{T{1}, T{0}, T{0}}, V{T{0}, T{1}, T{0}});
    const auto extrinsic = Matrix3<T>::fromRows(V{T{0}, T{1}, T{0}}, V{T{0}, T{0}, T{-1}}, V{T{-1}, T{0}, T{0}});
    const EulerAngles<T> e{halfPi, halfPi, T{0}};
    // sin/cos of pi/4 squared and sums of them: a few roundings; 8 eps absolute.
    const T tol = epsilons(T{8});
    const auto ri = toRotationMatrix(quaternionFromEuler(EulerOrder::IntrinsicXYZ, e));
    const auto re = toRotationMatrix(quaternionFromEuler(EulerOrder::ExtrinsicXYZ, e));
    REQUIRE(approxEqual(ri, intrinsic, tol, T{0}));
    REQUIRE(approxEqual(re, extrinsic, tol, T{0}));
    REQUIRE_FALSE(approxEqual(ri, extrinsic, T(0.5), T{0}));
    // Action on a vector: intrinsic maps +X to +Y (column 0), extrinsic maps +X to -Z.
    REQUIRE(approxEqual(rotate(quaternionFromEuler(EulerOrder::IntrinsicXYZ, e), V::unitX()), V::unitY(), tol, T{0}));
    REQUIRE(approxEqual(rotate(quaternionFromEuler(EulerOrder::ExtrinsicXYZ, e), V::unitX()), -V::unitZ(), tol,
                        T{0}));
    // Single-axis sanity: ZYX extrinsic with only the first angle set is the elementary rotation.
    const auto rz = toRotationMatrix(quaternionFromEuler(EulerOrder::ExtrinsicZYX, EulerAngles<T>{halfPi, T{0}, T{0}}));
    REQUIRE(approxEqual(rz, Matrix3<T>::fromRows(V{T{0}, T{-1}, T{0}}, V{T{1}, T{0}, T{0}}, V{T{0}, T{0}, T{1}}),
                        tol, T{0}));
}

TEMPLATE_TEST_CASE("quaternionFromEuler: extrinsic ABC (a, b, c) is intrinsic CBA (c, b, a)", "[euler]", float,
                   double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(99U);
    for (const auto& c : kOrders) {
        if (c.intrinsic) {
            continue;
        }
        const std::string reversed{c.sequence[2], c.sequence[1], c.sequence[0]};
        const OrderCase& partner = findOrder(true, reversed);
        INFO(describe(c) << " vs " << describe(partner));
        for (int i = 0; i < 25; ++i) {
            const EulerAngles<T> e{static_cast<T>(rng.uniform(-4.0, 4.0)), static_cast<T>(rng.uniform(-4.0, 4.0)),
                                   static_cast<T>(rng.uniform(-4.0, 4.0))};
            const EulerAngles<T> reversedAngles{e.third, e.second, e.first};
            const auto a = quaternionFromEuler(c.order, e);
            const auto b = quaternionFromEuler(partner.order, reversedAngles);
            // Same products with the same operands in the same association: a few ulps; the angular
            // distance floor is ~2 roundings, so 16 eps.
            REQUIRE(sameRotation(a, b, epsilons(T{16})));
        }
    }
}

TEMPLATE_TEST_CASE("quaternionFromEuler: zero angles give the identity exactly; one angle is axis-angle", "[euler]",
                   float, double) {
    using T = TestType;
    for (const auto& c : kOrders) {
        INFO(describe(c));
        REQUIRE(quaternionFromEuler(c.order, EulerAngles<T>{T{0}, T{0}, T{0}}) == Quaternion<T>::identity());
        const T angle = T(0.75);
        const auto q = quaternionFromEuler(c.order, EulerAngles<T>{angle, T{0}, T{0}});
        const auto expected = Quaternion<T>::fromAxisAngle(axisOf<T>(c.sequence[0]), angle);
        REQUIRE(approxEqual(q.x, expected.x, T{0}, T{0}));
        REQUIRE(approxEqual(q.y, expected.y, T{0}, T{0}));
        REQUIRE(approxEqual(q.z, expected.z, T{0}, T{0}));
        REQUIRE(approxEqual(q.w, expected.w, T{0}, T{0}));
    }
}

// ---- Decomposition: round trips and ranges ----------------------------------------------------

TEMPLATE_TEST_CASE("eulerFromQuaternion: random rotations round-trip and satisfy the ranges, all 24 orders", "[euler]",
                   float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(31415U);
    // 100 eps: a sample inside the snap band is reproduced to within the snap distance tau = 64 eps; the
    // remaining 36 eps cover the rounding of the decomposition and the reconstruction.
    const T tol = epsilons(T{100});
    for (const auto& c : kOrders) {
        INFO(describe(c));
        for (int i = 0; i < 1000; ++i) {
            const Quaternion<T> q = randomRotation<T>(rng);
            const EulerAngles<T> e = eulerFromQuaternion(c.order, q);
            checkRanges(c, e);
            REQUIRE(sameRotation(q, quaternionFromEuler(c.order, e), tol));
            // Also against the independent product.
            REQUIRE(sameRotation(q, expectedQuaternion(c, e), tol));
        }
    }
}

TEMPLATE_TEST_CASE("eulerFromQuaternion: canonical angles away from singularities are recovered", "[euler]", float,
                   double) {
    using T = TestType;
    constexpr T pi = std::numbers::pi_v<T>;
    const T outer[][2] = {{T(0.3), T(-2.1)}, {T(-2.9), T(3.0)}, {T(1.0), T(0.5)}, {T(-0.4), T(-1.7)}};
    const T tbSecond[] = {T(-1.2), T(-0.5), T(0.2), T(0.9), T(1.3)};  // >= 0.27 rad from +-pi/2
    const T properSecond[] = {T(0.4), T(1.0), T(1.7), T(2.5)};       // >= 0.4 rad from 0 and pi
    // Distance of the second angle from the singular value is >= 0.27 rad, so the outer angles are
    // amplified by at most ~1/sin(0.27) ~ 4 relative to the rounding of the decomposition (~10 eps);
    // 256 eps absolute is a justified check, not a bound.
    const T tol = epsilons(T{256});
    for (const auto& c : kOrders) {
        INFO(describe(c));
        const auto& seconds = isProper(c) ? std::vector<T>(std::begin(properSecond), std::end(properSecond))
                                          : std::vector<T>(std::begin(tbSecond), std::end(tbSecond));
        for (const auto& o : outer) {
            for (const T second : seconds) {
                const EulerAngles<T> in{o[0], second, o[1]};
                const EulerAngles<T> out = eulerFromQuaternion(c.order, quaternionFromEuler(c.order, in));
                INFO("in " << in.first << ", " << in.second << ", " << in.third << " out " << out.first << ", "
                           << out.second << ", " << out.third);
                REQUIRE(wrappedDifference(out.first, in.first) <= tol);
                REQUIRE(std::abs(out.second - in.second) <= tol);
                REQUIRE(wrappedDifference(out.third, in.third) <= tol);
            }
        }
    }
    static_cast<void>(pi);
}

// ---- Decomposition: gimbal lock -----------------------------------------------------------------

TEMPLATE_TEST_CASE("eulerFromQuaternion: both singularities snap exactly and reproduce the rotation, all 24 orders",
                   "[euler]", float, double) {
    using T = TestType;
    constexpr T pi = std::numbers::pi_v<T>;
    // Outer angles both non-zero and unequal, so a sign or sigma error in the singular branch changes the
    // rotation by an amount far above the tolerance.
    const T outer[][2] = {{T(0.3), T(0.5)}, {T(-1.1), T(0.4)}, {T(2.0), T(-0.7)}, {T(-2.6), T(-0.3)}};
    // tau = 64 eps is the snap distance; plus 16 eps for the rounding of the reconstruction.
    const T tol = epsilons(T{80});
    for (const auto& c : kOrders) {
        INFO(describe(c));
        for (const bool upper : {false, true}) {
            const T singular = isProper(c) ? (upper ? pi : T{0}) : (upper ? pi / T{2} : -pi / T{2});
            for (const auto& o : outer) {
                const EulerAngles<T> in{o[0], singular, o[1]};
                const Quaternion<T> q = quaternionFromEuler(c.order, in);
                const EulerAngles<T> out = eulerFromQuaternion(c.order, q);
                INFO((upper ? "upper " : "lower ") << "in " << in.first << ", " << in.third << " out " << out.first
                                                    << ", " << out.second << ", " << out.third);
                REQUIRE(out.third == T{0});
                REQUIRE(isSameSnapped(c, out.second, upper));
                checkRanges(c, out);
                REQUIRE(sameRotation(q, quaternionFromEuler(c.order, out), tol));
            }
        }
    }
}

TEMPLATE_TEST_CASE("eulerFromQuaternion: hand-derived gimbal-lock results (sign and sigma checks)", "[euler]", float,
                   double) {
    using T = TestType;
    constexpr T pi = std::numbers::pi_v<T>;
    // Extrinsic XYX (a, pi, c): R = Rx(c)·Ry(pi)·Rx(a) = Rx(c - a)·Ry(pi), and the snapped result
    // (first, pi, 0) is Ry(pi)·Rx(first) = Rx(-first)·Ry(pi), hence first = a - c.
    {
        const T a = T(0.3);
        const T c = T(0.5);
        const auto out = eulerFromQuaternion(EulerOrder::ExtrinsicXYX, quaternionFromEuler(EulerOrder::ExtrinsicXYX,
                                                                                         EulerAngles<T>{a, pi, c}));
        REQUIRE(out.third == T{0});
        REQUIRE(out.second == pi);
        // Input angles have rounding ~2 eps each; 16 eps absolute.
        REQUIRE(std::abs(out.first - (a - c)) <= epsilons(T{16}));
    }
    // Intrinsic ZXY (a, -pi/2, c): R = Rz(a)·Rx(-pi/2)·Ry(c) = Rz(a - c)·Rx(-pi/2) because
    // Rx(-pi/2) maps +Y to -Z; the snapped result (first, -pi/2, 0) gives first = a - c.
    for (const T a : {T(0.7), T(-1.9)}) {
        for (const T c : {T(-0.4), T(2.2)}) {
            const auto out = eulerFromQuaternion(
                EulerOrder::IntrinsicZXY,
                quaternionFromEuler(EulerOrder::IntrinsicZXY, EulerAngles<T>{a, -pi / T{2}, c}));
            REQUIRE(out.third == T{0});
            REQUIRE(out.second == -pi / T{2});
            REQUIRE(wrappedDifference(out.first, a - c) <= epsilons(T{16}));
        }
    }
}

TEMPLATE_TEST_CASE("eulerFromQuaternion: offsets inside and outside the snap band, all 24 orders", "[euler]", float,
                   double) {
    using T = TestType;
    constexpr T pi = std::numbers::pi_v<T>;
    const T eps = std::numeric_limits<T>::epsilon();
    const T outer[][2] = {{T(0.3), T(0.5)}, {T(-1.1), T(0.4)}};
    for (const auto& c : kOrders) {
        INFO(describe(c));
        for (const bool upper : {false, true}) {
            const T singular = isProper(c) ? (upper ? pi : T{0}) : (upper ? pi / T{2} : -pi / T{2});
            const T inward = upper ? T{-1} : T{1};  // toward the interior of the canonical range
            for (const auto& o : outer) {
                // Comfortably inside tau = 64 eps: 4 eps and 32 eps. Snapped; the rotation moves by at most
                // about tau, plus 16 eps slack.
                for (const T offset : {T{4} * eps, T{32} * eps}) {
                    const EulerAngles<T> in{o[0], singular + inward * offset, o[1]};
                    const Quaternion<T> q = quaternionFromEuler(c.order, in);
                    const EulerAngles<T> out = eulerFromQuaternion(c.order, q);
                    INFO("inside, offset " << offset << " out " << out.first << ", " << out.second << ", "
                                           << out.third);
                    REQUIRE(out.third == T{0});
                    REQUIRE(isSameSnapped(c, out.second, upper));
                    REQUIRE(sameRotation(q, quaternionFromEuler(c.order, out), epsilons(T{80})));
                }
                // Comfortably outside tau: 128 eps and 1000 eps. Not a snapped value; the regular branch
                // reproduces the rotation (tolerance 64 eps: rounding only, no snap).
                for (const T offset : {T{128} * eps, T{1000} * eps}) {
                    const EulerAngles<T> in{o[0], singular + inward * offset, o[1]};
                    const Quaternion<T> q = quaternionFromEuler(c.order, in);
                    const EulerAngles<T> out = eulerFromQuaternion(c.order, q);
                    INFO("outside, offset " << offset << " out " << out.first << ", " << out.second << ", "
                                            << out.third);
                    REQUIRE_FALSE(isSameSnapped(c, out.second, upper));
                    REQUIRE_FALSE(isSameSnapped(c, out.second, !upper));
                    REQUIRE(sameRotation(q, quaternionFromEuler(c.order, out), epsilons(T{64})));
                    // The second angle is well-conditioned: it matches the input to a few roundings.
                    REQUIRE(std::abs(out.second - in.second) <= epsilons(T{16}));
                }
            }
        }
    }
}

TEMPLATE_TEST_CASE("eulerFromQuaternion: outer angles at +-pi", "[euler]", float, double) {
    using T = TestType;
    constexpr T pi = std::numbers::pi_v<T>;
    // Regular second angles only; near +-pi the output may land on either side of the wrap boundary, so the
    // check is the rotation (64 eps) and the ranges.
    for (const auto& c : kOrders) {
        INFO(describe(c));
        const T second = isProper(c) ? T(1.1) : T(0.6);
        for (const T first : {pi, -pi}) {
            for (const T third : {pi, -pi, T(0.5)}) {
                const EulerAngles<T> in{first, second, third};
                const Quaternion<T> q = quaternionFromEuler(c.order, in);
                const EulerAngles<T> out = eulerFromQuaternion(c.order, q);
                checkRanges(c, out);
                REQUIRE(sameRotation(q, quaternionFromEuler(c.order, out), epsilons(T{64})));
            }
        }
    }
}

TEMPLATE_TEST_CASE("eulerFromQuaternion: q and -q give the same rotation", "[euler]", float, double) {
    using T = TestType;
    constexpr T pi = std::numbers::pi_v<T>;
    arnsf_test::DeterministicRng rng(555U);
    for (const auto& c : kOrders) {
        INFO(describe(c));
        for (int i = 0; i < 200; ++i) {
            const Quaternion<T> q = randomRotation<T>(rng);
            const Quaternion<T> n = Quaternion<T>::fromXYZW(-q.x, -q.y, -q.z, -q.w);
            const EulerAngles<T> a = eulerFromQuaternion(c.order, q);
            const EulerAngles<T> b = eulerFromQuaternion(c.order, n);
            checkRanges(c, b);
            REQUIRE(sameRotation(quaternionFromEuler(c.order, a), quaternionFromEuler(c.order, b), epsilons(T{200})));
            // Comparing the angles themselves only far from gimbal lock, where they are well-conditioned
            // (>= 0.1 rad; amplification <= ~10 on rounding of a few eps), modulo the 2*pi wrap.
            const T distance = isProper(c) ? std::min(a.second, pi - a.second)
                                           : std::min(a.second + pi / T{2}, pi / T{2} - a.second);
            if (distance > T(0.1)) {
                REQUIRE(wrappedDifference(a.first, b.first) <= epsilons(T{256}));
                REQUIRE(std::abs(a.second - b.second) <= epsilons(T{256}));
                REQUIRE(wrappedDifference(a.third, b.third) <= epsilons(T{256}));
            }
        }
    }
}

TEMPLATE_TEST_CASE("eulerFromQuaternion: identity input", "[euler]", float, double) {
    using T = TestType;
    for (const auto& c : kOrders) {
        INFO(describe(c));
        const EulerAngles<T> out = eulerFromQuaternion(c.order, Quaternion<T>::identity());
        // Proper orders: the lower singular branch with a = 1, b = c = d = 0 gives exact zeros. Tait-Bryan
        // orders: second = 2*atan2(1, 1) - pi/2, which depends on the platform atan2 (the product 2*atan2(1,1)
        // is within an ulp or two of pi/2): stated tolerance 4 eps, not exact equality.
        if (isProper(c)) {
            REQUIRE(out.first == T{0});
            REQUIRE(out.second == T{0});
            REQUIRE(out.third == T{0});
        } else {
            REQUIRE(std::abs(out.first) <= epsilons(T{4}));
            REQUIRE(std::abs(out.second) <= epsilons(T{4}));
            REQUIRE(std::abs(out.third) <= epsilons(T{4}));
        }
        REQUIRE(sameRotation(Quaternion<T>::identity(), quaternionFromEuler(c.order, out), epsilons(T{80})));
    }
}

TEMPLATE_TEST_CASE("eulerFromQuaternion: axis-aligned rotations of 90 degrees (regular and gimbal cases)", "[euler]",
                   float, double) {
    using T = TestType;
    constexpr T pi = std::numbers::pi_v<T>;
    const T h = std::sqrt(T(0.5));
    // Rotation by 90 degrees about each axis, as an exact-ish quaternion (h = sqrt(1/2) to 1 ulp).
    const Quaternion<T> rotations[] = {Quaternion<T>::fromXYZW(h, T{0}, T{0}, h), Quaternion<T>::fromXYZW(T{0}, h, T{0}, h),
                                       Quaternion<T>::fromXYZW(T{0}, T{0}, h, h)};
    for (const auto& c : kOrders) {
        INFO(describe(c));
        for (const auto& q : rotations) {
            const EulerAngles<T> out = eulerFromQuaternion(c.order, q);
            checkRanges(c, out);
            REQUIRE(sameRotation(q, quaternionFromEuler(c.order, out), epsilons(T{100})));
        }
    }
    // Extrinsic ZYX (yaw-like first angle about z): the elementary rotation about Z is recovered exactly as
    // (pi/2, 0, 0) up to rounding.
    const auto z = eulerFromQuaternion(EulerOrder::ExtrinsicZYX, rotations[2]);
    REQUIRE(std::abs(z.first - pi / T{2}) <= epsilons(T{8}));
    REQUIRE(std::abs(z.second) <= epsilons(T{8}));
    REQUIRE(std::abs(z.third) <= epsilons(T{8}));
}

// ---- Level-0 behaviour (inactive assertions) -----------------------------------------------------

#if ARNSF_ASSERT_LEVEL == 0
TEMPLATE_TEST_CASE("Level 0: unlisted EulerOrder gives a finite result and no undefined behaviour", "[euler]", float,
                   double) {
    using T = TestType;
    const Quaternion<T> q = Quaternion<T>::fromXYZW(T(0.1), T(0.2), T(0.3), std::sqrt(T(1) - T(0.14)));
    for (const unsigned raw : {24U, 25U, 100U, 255U}) {
        const auto order = static_cast<EulerOrder>(static_cast<std::uint8_t>(raw));
        const Quaternion<T> fromAngles = quaternionFromEuler(order, EulerAngles<T>{T{1}, T{2}, T{3}});
        const EulerAngles<T> angles = eulerFromQuaternion(order, q);
        REQUIRE(fromAngles == Quaternion<T>::identity());
        REQUIRE(angles == EulerAngles<T>{});
        REQUIRE(isFinite(angles.first));
    }
}

TEMPLATE_TEST_CASE("Level 0: benign invalid inputs (scale, zero quaternion, NaN)", "[euler]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(8U);
    for (const auto& c : kOrders) {
        INFO(describe(c));
        // Scale invariance of the decomposition: 2*q has the angles of q (scaling by 2 is exact).
        const Quaternion<T> q = randomRotation<T>(rng);
        const Quaternion<T> scaled = Quaternion<T>::fromXYZW(T{2} * q.x, T{2} * q.y, T{2} * q.z, T{2} * q.w);
        const EulerAngles<T> a = eulerFromQuaternion(c.order, q);
        const EulerAngles<T> b = eulerFromQuaternion(c.order, scaled);
        REQUIRE(wrappedDifference(a.first, b.first) <= epsilons(T{8}));
        REQUIRE(std::abs(a.second - b.second) <= epsilons(T{8}));
        REQUIRE(wrappedDifference(a.third, b.third) <= epsilons(T{8}));
        // A zero quaternion gives finite angles.
        const EulerAngles<T> zero = eulerFromQuaternion(c.order, Quaternion<T>::fromXYZW(T{0}, T{0}, T{0}, T{0}));
        REQUIRE(isFinite(zero.first));
        REQUIRE(isFinite(zero.second));
        REQUIRE(isFinite(zero.third));
        // NaN propagates (no snapping, no crash).
        const T nan = std::numeric_limits<T>::quiet_NaN();
        const EulerAngles<T> bad = eulerFromQuaternion(c.order, Quaternion<T>::fromXYZW(nan, T{0}, T{0}, T{1}));
        REQUIRE((std::isnan(bad.first) || std::isnan(bad.second) || std::isnan(bad.third)));
    }
}
#endif
