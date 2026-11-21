// SPDX-License-Identifier: Apache-2.0
//
// The five mandatory convention tests of TECHNICAL_SPECIFICATION §8.4 (M0-AC-17).

#include <arnsf/math/matrix3.hpp>
#include <arnsf/math/quaternion.hpp>
#include <arnsf/math/transform.hpp>
#include <arnsf/math/vector3.hpp>

#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <numbers>

using namespace arnsf::math;
using arnsf_test::epsilons;

TEMPLATE_TEST_CASE("Convention 1: +pi/2 about +Z rotates +X to +Y and +Y to -X", "[conventions]", float, double) {
    using T = TestType;
    const auto q = Quaternion<T>::fromAxisAngle(Vector3<T>::unitZ(), std::numbers::pi_v<T> / T{2});
    // Tolerance: sin/cos of pi/2 are correctly rounded to within 1 ulp and rotate()
    // adds a few roundings; components of magnitude <= 1 => 8 eps absolute.
    const T tol = epsilons(T{8});
    REQUIRE(approxEqual(rotate(q, Vector3<T>::unitX()), Vector3<T>::unitY(), tol, T{0}));
    REQUIRE(approxEqual(rotate(q, Vector3<T>::unitY()), -Vector3<T>::unitX(), tol, T{0}));
    REQUIRE(approxEqual(rotate(q, Vector3<T>::unitZ()), Vector3<T>::unitZ(), tol, T{0}));
}

TEMPLATE_TEST_CASE("Convention 2: rotation matrix of +pi/2 about +Z, row and column-major layout", "[conventions]",
                   float, double) {
    using T = TestType;
    const auto q = Quaternion<T>::fromAxisAngle(Vector3<T>::unitZ(), std::numbers::pi_v<T> / T{2});
    const Matrix3<T> r = toRotationMatrix(q);
    const auto expected = Matrix3<T>::fromRows({T{0}, T{-1}, T{0}}, {T{1}, T{0}, T{0}}, {T{0}, T{0}, T{1}});
    // Entries are products of sin/cos(pi/4) values: 8 eps absolute.
    const T tol = epsilons(T{8});
    REQUIRE(approxEqual(r, expected, tol, T{0}));
    // data() lists the matrix column by column.
    const std::array<T, 9> columnMajor{T{0}, T{1}, T{0}, T{-1}, T{0}, T{0}, T{0}, T{0}, T{1}};
    for (std::size_t i = 0; i < 9; ++i) {
        REQUIRE(approxEqual(r.data()[i], columnMajor[i], tol, T{0}));
    }
    // M * v agrees with rotate(q, v).
    REQUIRE(approxEqual(r * Vector3<T>::unitX(), rotate(q, Vector3<T>::unitX()), tol, T{0}));
}

TEMPLATE_TEST_CASE("Convention 3: (T_AB * T_BC).apply(p) == T_AB.apply(T_BC.apply(p))", "[conventions]", float,
                   double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(301U);
    for (int i = 0; i < 1000; ++i) {
        const Transform<T> ab{arnsf_test::randomUnitQuaternion<T>(rng), arnsf_test::randomVector<T>(rng, 10.0)};
        const Transform<T> bc{arnsf_test::randomUnitQuaternion<T>(rng), arnsf_test::randomVector<T>(rng, 10.0)};
        const Vector3<T> p = arnsf_test::randomVector<T>(rng, 10.0);
        // Magnitudes stay below ~30; two rotations and two additions on each side
        // accumulate O(10) roundings: 64 eps * 30 absolute.
        const T tol = epsilons(T{64}) * T{30};
        REQUIRE(approxEqual((ab * bc).apply(p), ab.apply(bc.apply(p)), tol, T{0}));
    }
}

TEMPLATE_TEST_CASE("Convention 4: inverse(T_AB) * T_AB == identity", "[conventions]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(302U);
    for (int i = 0; i < 1000; ++i) {
        const Transform<T> ab{arnsf_test::randomUnitQuaternion<T>(rng), arnsf_test::randomVector<T>(rng, 10.0)};
        const Transform<T> id = inverse(ab) * ab;
        // Rotation: product of q and conj(q) deviates from identity by O(eps);
        // angularDistance ~ 2|vec| => 16 eps radians.
        REQUIRE(sameRotation(id.rotation, Quaternion<T>::identity(), epsilons(T{16})));
        // Translation: -R^T t rotated back and added to t, |t| <= ~17: 64 eps * 20.
        REQUIRE(approxEqual(id.translation, Vector3<T>::zero(), epsilons(T{64}) * T{20}, T{0}));
    }
}

TEMPLATE_TEST_CASE("Convention 5: q * conj(q) == identity and sameRotation(q, -q, 0)", "[conventions]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(303U);
    for (int i = 0; i < 1000; ++i) {
        const auto q = arnsf_test::randomUnitQuaternion<T>(rng);
        const auto product = q * conjugate(q);
        // Vector part cancels exactly (identical products, no FP contraction);
        // w = |q|^2 = 1 within the normalization error: 8 eps.
        REQUIRE(product.x == T{0});
        REQUIRE(product.y == T{0});
        REQUIRE(product.z == T{0});
        REQUIRE(approxEqual(product.w, T{1}, epsilons(T{8}), T{0}));
        REQUIRE(sameRotation(q, -q, T{0}));
    }
}
