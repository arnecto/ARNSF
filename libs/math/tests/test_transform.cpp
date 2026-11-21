// SPDX-License-Identifier: Apache-2.0
//
// Transform (TECHNICAL_SPECIFICATION §8.2, §8.4; M0-AC-16, M0-AC-17).

#include <arnsf/math/transform.hpp>

#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <numbers>
#include <type_traits>

using namespace arnsf::math;
using arnsf_test::epsilons;

static_assert(std::is_aggregate_v<Transformd>);
static_assert(std::is_trivially_copyable_v<Transformd> && std::is_standard_layout_v<Transformd>);

TEMPLATE_TEST_CASE("Transform: default and identity() leave points unchanged", "[transform]", float, double) {
    using T = TestType;
    const Transform<T> t;
    REQUIRE(t == Transform<T>::identity());
    REQUIRE(t.rotation == Quaternion<T>::identity());
    REQUIRE(t.translation == Vector3<T>::zero());
    const Vector3<T> p{T{1}, T{-2}, T{3}};
    REQUIRE(t.apply(p) == p);
}

TEMPLATE_TEST_CASE("Transform: aggregate order is rotation, translation; apply = R*p + t", "[transform]", float,
                   double) {
    using T = TestType;
    const auto q = Quaternion<T>::fromAxisAngle(Vector3<T>::unitZ(), std::numbers::pi_v<T> / T{2});
    const Transform<T> t{q, Vector3<T>{T{10}, T{0}, T{0}}};
    // +X rotated to +Y, then translated: (10, 1, 0). Tolerance as in convention 1, scaled by 10.
    const T tol = epsilons(T{8}) * T{10};
    REQUIRE(approxEqual(t.apply(Vector3<T>::unitX()), Vector3<T>{T{10}, T{1}, T{0}}, tol, T{0}));
    // rotate() ignores the translation (directions).
    REQUIRE(approxEqual(t.rotate(Vector3<T>::unitX()), Vector3<T>::unitY(), epsilons(T{8}), T{0}));
}

TEMPLATE_TEST_CASE("Transform: composition associativity and inverse round trip (property)", "[transform]", float,
                   double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(501U);
    for (int i = 0; i < 1000; ++i) {
        const Transform<T> ab{arnsf_test::randomUnitQuaternion<T>(rng), arnsf_test::randomVector<T>(rng, 10.0)};
        const Transform<T> bc{arnsf_test::randomUnitQuaternion<T>(rng), arnsf_test::randomVector<T>(rng, 10.0)};
        const Transform<T> cd{arnsf_test::randomUnitQuaternion<T>(rng), arnsf_test::randomVector<T>(rng, 10.0)};
        const Vector3<T> p = arnsf_test::randomVector<T>(rng, 10.0);
        // Magnitudes below ~50, three rotations per side: 128 eps * 50 absolute.
        const T tol = epsilons(T{128}) * T{50};
        REQUIRE(approxEqual(((ab * bc) * cd).apply(p), (ab * (bc * cd)).apply(p), tol, T{0}));
        // inverse(T_AB) maps A back to B.
        const Vector3<T> pA = ab.apply(p);
        REQUIRE(approxEqual(inverse(ab).apply(pA), p, tol, T{0}));
        REQUIRE(sameRotation((ab * inverse(ab)).rotation, Quaternion<T>::identity(), epsilons(T{16})));
    }
}
