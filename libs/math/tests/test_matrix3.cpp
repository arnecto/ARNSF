// SPDX-License-Identifier: Apache-2.0
//
// Matrix3 (TECHNICAL_SPECIFICATION §8.4; M0-AC-16, M0-AC-17).

#include <arnsf/math/matrix3.hpp>
#include <arnsf/math/quaternion.hpp>

#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <type_traits>

using namespace arnsf::math;
using arnsf_test::epsilons;

static_assert(!std::is_aggregate_v<Matrix3d>);
static_assert(std::is_trivially_copyable_v<Matrix3f> && std::is_standard_layout_v<Matrix3f>);
static_assert(sizeof(Matrix3f) == 9 * sizeof(float));
static_assert(sizeof(Matrix3d) == 9 * sizeof(double));

namespace {
// Random matrix with singular values in [0.5, 2]: R1 * diag(s) * R2 (condition <= 4 in 2-norm).
template <class T>
Matrix3<T> wellConditioned(arnsf_test::DeterministicRng& rng) {
    const auto r1 = toRotationMatrix(arnsf_test::randomUnitQuaternion<T>(rng));
    const auto r2 = toRotationMatrix(arnsf_test::randomUnitQuaternion<T>(rng));
    const Vector3<T> s{static_cast<T>(rng.uniform(0.5, 2.0)), static_cast<T>(rng.uniform(0.5, 2.0)),
                       static_cast<T>(rng.uniform(0.5, 2.0))};
    return r1 * Matrix3<T>::diagonal(s) * r2;
}
}  // namespace

TEMPLATE_TEST_CASE("Matrix3: default is zero; factories; column-major data()", "[matrix3]", float, double) {
    using T = TestType;
    using M = Matrix3<T>;
    REQUIRE(M{} == M::zero());
    const M m = M::fromRows({T{1}, T{2}, T{3}}, {T{4}, T{5}, T{6}}, {T{7}, T{8}, T{9}});
    for (std::size_t row = 0; row < 3; ++row) {
        for (std::size_t col = 0; col < 3; ++col) {
            REQUIRE(m.data()[col * 3 + row] == m(row, col));
            REQUIRE(m(row, col) == static_cast<T>(row * 3 + col + 1));
        }
    }
    REQUIRE(m.row(1) == Vector3<T>{T{4}, T{5}, T{6}});
    REQUIRE(m.column(1) == Vector3<T>{T{2}, T{5}, T{8}});
    REQUIRE(M::fromColumns(m.column(0), m.column(1), m.column(2)) == m);
    REQUIRE(transpose(m) == M::fromColumns(m.row(0), m.row(1), m.row(2)));
    REQUIRE(M::identity() == M::diagonal({T{1}, T{1}, T{1}}));

    M n = m;
    n.setColumn(2, Vector3<T>{T{0}, T{0}, T{1}});
    REQUIRE(n.column(2) == Vector3<T>::unitZ());
    n(0, 0) = T{42};
    REQUIRE(n.data()[0] == T{42});
}

TEMPLATE_TEST_CASE("Matrix3: products, sums and determinant", "[matrix3]", float, double) {
    using T = TestType;
    using M = Matrix3<T>;
    using V = Vector3<T>;
    const M m = M::fromRows({T{2}, T{0}, T{1}}, {T{1}, T{3}, T{0}}, {T{0}, T{1}, T{4}});
    REQUIRE(M::identity() * m == m);
    REQUIRE(m * M::identity() == m);
    REQUIRE(m * V{T{1}, T{1}, T{1}} == V{T{3}, T{4}, T{5}});
    REQUIRE(m + m == m * T{2});
    REQUIRE(T{2} * m == m * T{2});
    REQUIRE(m - m == M::zero());
    REQUIRE(determinant(m) == T{25});  // 2*(12-1) - 0 + 1*(1-0)
    REQUIRE(determinant(M::identity()) == T{1});
}

TEMPLATE_TEST_CASE("tryInverse(m) * m == I for well-conditioned m (property)", "[matrix3]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(201U);
    for (int i = 0; i < 1000; ++i) {
        const auto m = wellConditioned<T>(rng);
        const auto inv = tryInverse(m);
        REQUIRE(inv.has_value());
        // Error of the product is about kappa * eps * small constant; kappa_inf <= ~12
        // here: 256 eps absolute on entries of magnitude <= 1.
        REQUIRE(approxEqual(*inv * m, Matrix3<T>::identity(), epsilons(T{256}), T{0}));
        REQUIRE(approxEqual(inverse(m), *inv, epsilons(T{0}), T{0}));  // identical computation
    }
}

TEMPLATE_TEST_CASE("tryInverse rejects singular matrices", "[matrix3]", float, double) {
    using T = TestType;
    using M = Matrix3<T>;
    REQUIRE_FALSE(tryInverse(M::zero()).has_value());
    // Rank 2: third row = first + second.
    REQUIRE_FALSE(tryInverse(M::fromRows({T{1}, T{2}, T{3}}, {T{4}, T{5}, T{6}}, {T{5}, T{7}, T{9}})).has_value());
    REQUIRE_FALSE(tryInverse(M::fromRows({T{1}, T{2}, T{3}}, {T{4}, T{5}, T{6}}, {T{7}, T{8}, T{9}})).has_value());
    REQUIRE_FALSE(tryInverse(M::diagonal({std::numeric_limits<T>::infinity(), T{1}, T{1}})).has_value());
}

TEMPLATE_TEST_CASE("tryInverse uses a relative condition-number limit", "[matrix3]", float, double) {
    using T = TestType;
    using M = Matrix3<T>;
    // kappa_inf = 1/d. Default limit 1/sqrt(eps): ~6.7e7 (double), ~2.9e3 (float).
    const T illConditioned = std::is_same_v<T, float> ? T(1e-4) : T(1e-9);  // kappa above the limit
    const T acceptable = std::is_same_v<T, float> ? T(1e-3) : T(1e-7);      // kappa below the limit
    REQUIRE_FALSE(tryInverse(M::diagonal({T{1}, T{1}, illConditioned})).has_value());
    REQUIRE(tryInverse(M::diagonal({T{1}, T{1}, acceptable})).has_value());
    // A caller-supplied limit overrides the default.
    REQUIRE(tryInverse(M::diagonal({T{1}, T{1}, illConditioned}), T(1e12)).has_value());
    REQUIRE_FALSE(tryInverse(M::diagonal({T{1}, T{1}, T(0.1)}), T{5}).has_value());

    // Scale invariance inside the normal range of det: a well-conditioned matrix scaled by
    // tiny or huge factors stays invertible (a unit-dependent threshold on det would reject
    // the tiny one), and an ill-conditioned one stays rejected.
    arnsf_test::DeterministicRng rng(202U);
    const auto m = wellConditioned<T>(rng);
    const T tinyScale = std::is_same_v<T, float> ? T(1e-12) : T(1e-30);
    const T hugeScale = std::is_same_v<T, float> ? T(1e12) : T(1e30);
    REQUIRE(tryInverse(m * tinyScale).has_value());
    REQUIRE(tryInverse(m * hugeScale).has_value());
    REQUIRE_FALSE(tryInverse(M::diagonal({T{1}, T{1}, illConditioned}) * hugeScale).has_value());
    const auto scaledInverse = tryInverse(m * tinyScale);
    // Same bound as the well-conditioned property test: scaling by a power-of-ten
    // factor changes kappa only by rounding, so 256 eps still applies.
    REQUIRE(approxEqual(*scaledInverse * (m * tinyScale), M::identity(), epsilons(T{256}), T{0}));
}

TEMPLATE_TEST_CASE("Rotation matrices are orthonormal with determinant +1 (property)", "[matrix3]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(203U);
    for (int i = 0; i < 1000; ++i) {
        const auto r = toRotationMatrix(arnsf_test::randomUnitQuaternion<T>(rng));
        // Entries are sums of a few products of unit-quaternion components: 16 eps.
        REQUIRE(approxEqual(transpose(r) * r, Matrix3<T>::identity(), epsilons(T{16}), T{0}));
        REQUIRE(approxEqual(determinant(r), T{1}, epsilons(T{16}), T{0}));
    }
}
