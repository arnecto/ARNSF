// SPDX-License-Identifier: Apache-2.0
//
// Matrix4, part 1: storage, algebra, determinant and affine helpers (TECHNICAL_SPECIFICATION
// §8.4.4, §8.4.7). The inversion is not part of this header yet. Accuracy is UNVERIFIED
// (ADR-035): tolerances below are justified checks, not guarantees. Expected values marked
// "exact" use inputs whose arithmetic is exact (small integers, powers of two).

#include <arnsf/math/matrix4.hpp>

#include <arnsf_test/math_helpers.hpp>
#include <arnsf_test/rng.hpp>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <type_traits>

using namespace arnsf::math;
using arnsf_test::epsilons;

static_assert(!std::is_aggregate_v<Matrix4f> && !std::is_aggregate_v<Matrix4d>);
static_assert(std::is_trivially_copyable_v<Matrix4f> && std::is_standard_layout_v<Matrix4f>);
static_assert(std::is_trivially_copyable_v<Matrix4d> && std::is_standard_layout_v<Matrix4d>);
static_assert(sizeof(Matrix4f) == 16 * sizeof(float));
static_assert(sizeof(Matrix4d) == 16 * sizeof(double));
static_assert(std::is_same_v<Matrix4f, Matrix4<float>> && std::is_same_v<Matrix4d, Matrix4<double>>);
static_assert(Matrix4d{}.data()[15] == 0.0);  // default is zero and usable in constant expressions
static_assert(Matrix4d::identity().data()[15] == 1.0 && Matrix4d::identity().data()[1] == 0.0);

namespace {
// The inversion functions are out of scope of part 1 and must not exist.
template <class M>
concept HasTryInverse = requires(M m) { tryInverse(m); };
template <class M>
concept HasInverse = requires(M m) { inverse(m); };
template <class M>
concept HasTryAffineInverse = requires(M m) { tryAffineInverse(m); };
// Operations the specification excludes (matching Matrix3).
template <class M, class V>
concept HasVectorTimesMatrix = requires(M m, V v) { v * m; };
template <class M>
concept HasUnaryMinus = requires(M m) { -m; };
template <class M>
concept HasCompoundAssignment = requires(M a, M b) { a += b; };
template <class M, class S>
concept HasDivision = requires(M m, S s) { m / s; };
template <class M, class V3>
concept HasTimesVector3 = requires(M m, V3 v) { m * v; };
}  // namespace
static_assert(!HasTryInverse<Matrix4d> && !HasInverse<Matrix4d> && !HasTryAffineInverse<Matrix4d>);
static_assert(!HasVectorTimesMatrix<Matrix4d, Vector4d> && !HasUnaryMinus<Matrix4d>);
static_assert(!HasCompoundAssignment<Matrix4d> && !HasDivision<Matrix4d, double>);
static_assert(!HasTimesVector3<Matrix4d, Vector3d>);  // no m * Vector3 (§8.4.4)

namespace {
// Matrix with the distinct entries r*4 + c + 1 (row r, column c).
template <class T>
Matrix4<T> counting() {
    return Matrix4<T>::fromRows({T{1}, T{2}, T{3}, T{4}}, {T{5}, T{6}, T{7}, T{8}}, {T{9}, T{10}, T{11}, T{12}},
                                {T{13}, T{14}, T{15}, T{16}});
}

// Non-symmetric integer operands for the hand-computed products. A and B do not commute.
template <class T>
Matrix4<T> matA() {
    return Matrix4<T>::fromRows({T{1}, T{2}, T{3}, T{4}}, {T{5}, T{6}, T{7}, T{8}}, {T{2}, T{0}, T{1}, T{3}},
                                {T{0}, T{1}, T{4}, T{2}});
}
template <class T>
Matrix4<T> matB() {
    return Matrix4<T>::fromRows({T{0}, T{1}, T{0}, T{2}}, {T{3}, T{0}, T{1}, T{0}}, {T{1}, T{1}, T{0}, T{0}},
                                {T{0}, T{2}, T{5}, T{1}});
}

// Elementary rotation about +Z by pi/2 as a unit quaternion: (0, 0, sin(pi/4), cos(pi/4)).
template <class T>
Quaternion<T> quarterTurnZ() {
    return Quaternion<T>::fromAxisAngle(Vector3<T>::unitZ(), std::numbers::pi_v<T> / T{2});
}

// A position-dependent test for functions that must look at every element.
constexpr std::size_t kElements = 16;
}  // namespace

TEMPLATE_TEST_CASE("Matrix4: default is zero; zero, identity, diagonal", "[matrix4]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const M d;
    for (std::size_t i = 0; i < kElements; ++i) {
        REQUIRE(d.data()[i] == T{0});
        REQUIRE(M::zero().data()[i] == T{0});
        REQUIRE(M::identity().data()[i] == ((i % 5 == 0) ? T{1} : T{0}));  // diagonal at 0, 5, 10, 15
    }
    REQUIRE(M::zero() == d);
    const M diag = M::diagonal({T{2}, T{3}, T{5}, T{7}});
    for (std::size_t r = 0; r < 4; ++r) {
        for (std::size_t c = 0; c < 4; ++c) {
            const std::array<T, 4> expected{T{2}, T{3}, T{5}, T{7}};
            REQUIRE(diag(r, c) == (r == c ? expected[r] : T{0}));
        }
    }
    REQUIRE(M::identity() == M::diagonal({T{1}, T{1}, T{1}, T{1}}));
}

TEMPLATE_TEST_CASE("Matrix4: column-major layout, data()[col*4+row] == m(row, col)", "[matrix4]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const M m = counting<T>();
    for (std::size_t row = 0; row < 4; ++row) {
        for (std::size_t col = 0; col < 4; ++col) {
            REQUIRE(m.data()[col * 4 + row] == m(row, col));
            REQUIRE(m(row, col) == static_cast<T>(row * 4 + col + 1));
        }
    }
    // Column-major memory order of the counting matrix: column 0 holds 1, 5, 9, 13.
    const std::array<T, 16> expectedMemory{T{1}, T{5}, T{9},  T{13}, T{2}, T{6}, T{10}, T{14},
                                           T{3}, T{7}, T{11}, T{15}, T{4}, T{8}, T{12}, T{16}};
    for (std::size_t i = 0; i < kElements; ++i) {
        REQUIRE(m.data()[i] == expectedMemory[i]);
    }
    // Mutable access writes the same element.
    M n = m;
    n(1, 2) = T{-1};
    REQUIRE(n.data()[2 * 4 + 1] == T{-1});
    n.data()[3 * 4 + 0] = T{-2};
    REQUIRE(n(0, 3) == T{-2});
}

TEMPLATE_TEST_CASE("Matrix4: row, column, setColumn, fromColumns, fromRows", "[matrix4]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    using V = Vector4<T>;
    const M m = counting<T>();
    REQUIRE(m.row(1) == V{T{5}, T{6}, T{7}, T{8}});
    REQUIRE(m.row(3) == V{T{13}, T{14}, T{15}, T{16}});
    REQUIRE(m.column(1) == V{T{2}, T{6}, T{10}, T{14}});
    REQUIRE(m.column(3) == V{T{4}, T{8}, T{12}, T{16}});
    REQUIRE(M::fromColumns(m.column(0), m.column(1), m.column(2), m.column(3)) == m);
    REQUIRE(M::fromRows(m.row(0), m.row(1), m.row(2), m.row(3)) == m);
    REQUIRE(transpose(m) == M::fromColumns(m.row(0), m.row(1), m.row(2), m.row(3)));
    REQUIRE(M::fromColumns(V::unitX(), V::unitY(), V::unitZ(), V::unitW()) == M::identity());
    for (std::size_t i = 0; i < 4; ++i) {
        M n = m;
        n.setColumn(i, V{T{-1}, T{-2}, T{-3}, T{-4}});
        REQUIRE(n.column(i) == V{T{-1}, T{-2}, T{-3}, T{-4}});
        for (std::size_t j = 0; j < 4; ++j) {
            if (j != i) {
                REQUIRE(n.column(j) == m.column(j));  // the other columns are untouched
            }
        }
    }
}

TEMPLATE_TEST_CASE("Matrix4: operator== is exact IEEE equality", "[matrix4]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const T nan = std::numeric_limits<T>::quiet_NaN();
    for (std::size_t i = 0; i < kElements; ++i) {
        M a;
        M b;
        a.data()[i] = T{0};
        b.data()[i] = -T{0};
        REQUIRE(a == b);  // -0 == +0
        a.data()[i] = nan;
        REQUIRE_FALSE(a == a);  // NaN is unequal to everything, including itself
        REQUIRE_FALSE(a == b);
        M c;
        c.data()[i] = std::nextafter(T{0}, T{1});
        REQUIRE_FALSE(c == M{});  // one differing element at each position
    }
}

TEMPLATE_TEST_CASE("Matrix4: isFinite and approxEqual see each of the 16 elements", "[matrix4]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const T inf = std::numeric_limits<T>::infinity();
    const T nan = std::numeric_limits<T>::quiet_NaN();
    const M base = counting<T>();
    REQUIRE(isFinite(base));
    REQUIRE(approxEqual(base, base, T{0}, T{0}));
    for (std::size_t i = 0; i < kElements; ++i) {
        INFO("element " << i);
        for (const T bad : {nan, inf, -inf}) {
            M m = base;
            m.data()[i] = bad;
            REQUIRE_FALSE(isFinite(m));
        }
        // approxEqual: a difference of 1 in one element, tolerance 0.5 absolute -> false;
        // tolerance 1 -> true (|a-b| <= tol is inclusive); exact because the values are small integers.
        M other = base;
        other.data()[i] += T{1};
        REQUIRE_FALSE(approxEqual(base, other, T(0.5), T{0}));
        REQUIRE(approxEqual(base, other, T{1}, T{0}));
        // Relative tolerance: |a - b| = 1 <= 0.5 * max(|a|, |b|) holds for every element, because the
        // elements are 1..16 and the larger of the two is at least 2 (inclusive for the element 1).
        REQUIRE(approxEqual(base, other, T{0}, T(0.5)));
        // NaN never compares equal; equal infinities do.
        M withNan = base;
        withNan.data()[i] = nan;
        REQUIRE_FALSE(approxEqual(withNan, withNan, T{1}, T{1}));
        M withInf = base;
        withInf.data()[i] = inf;
        REQUIRE(approxEqual(withInf, withInf, T{0}, T{0}));
        REQUIRE_FALSE(approxEqual(withInf, base, static_cast<T>(1e30), T{0}));
    }
}

// ---- Algebra ---------------------------------------------------------------------------------

TEMPLATE_TEST_CASE("Matrix4: M * v against a hand-computed value (exact)", "[matrix4]", float, double) {
    using T = TestType;
    using V = Vector4<T>;
    const Matrix4<T> a = matA<T>();
    // Row r of A times (1, 2, 3, 4): 1+4+9+16, 5+12+21+32, 2+0+3+12, 0+2+12+8.
    REQUIRE(a * V{T{1}, T{2}, T{3}, T{4}} == V{T{30}, T{70}, T{17}, T{22}});
    // A column vector: M * e_j is column j (a row-vector convention would give row j).
    REQUIRE(a * V::unitX() == V{T{1}, T{5}, T{2}, T{0}});
    REQUIRE(a * V::unitW() == V{T{4}, T{8}, T{3}, T{2}});
    REQUIRE(Matrix4<T>::identity() * V{T{1}, T{2}, T{3}, T{4}} == V{T{1}, T{2}, T{3}, T{4}});
    REQUIRE(Matrix4<T>::zero() * V{T{1}, T{2}, T{3}, T{4}} == V::zero());
}

TEMPLATE_TEST_CASE("Matrix4: A * B against a hand-computed value (exact), order of application", "[matrix4]", float,
                   double) {
    using T = TestType;
    using M = Matrix4<T>;
    using V = Vector4<T>;
    const M a = matA<T>();
    const M b = matB<T>();
    // Hand computation: (AB)(r, c) = row r of A . column c of B.
    const M ab = M::fromRows({T{9}, T{12}, T{22}, T{6}}, {T{25}, T{28}, T{46}, T{18}}, {T{1}, T{9}, T{15}, T{7}},
                             {T{7}, T{8}, T{11}, T{2}});
    REQUIRE(a * b == ab);
    REQUIRE_FALSE(b * a == ab);  // the product does not commute, so the order is observable
    // B is applied first: (A*B) v == A (B v).
    const V v{T{1}, T{-2}, T{3}, T{-4}};
    REQUIRE((a * b) * v == a * (b * v));
    REQUIRE((b * a) * v == b * (a * v));
    // Hand value: B v = (0-2+0-8, 3+0+3+0, 1-2+0+0, 0-4+15-4) = (-10, 6, -1, 7);
    // A (B v) = (-10+12-3+28, -50+36-7+56, -20+0-1+21, 0+6-4+14) = (27, 35, 0, 16).
    REQUIRE(b * v == V{T{-10}, T{6}, T{-1}, T{7}});
    REQUIRE(a * (b * v) == V{T{27}, T{35}, T{0}, T{16}});
    REQUIRE((a * b) * v == V{T{27}, T{35}, T{0}, T{16}});
    // Identity and zero.
    REQUIRE(M::identity() * a == a);
    REQUIRE(a * M::identity() == a);
    REQUIRE(M::zero() * a == M::zero());
    REQUIRE(a * M::zero() == M::zero());
    // Associativity of three small-integer factors (exact).
    REQUIRE((a * b) * counting<T>() == a * (b * counting<T>()));
}

TEMPLATE_TEST_CASE("Matrix4: transpose, element-wise sums and scalar products (exact)", "[matrix4]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const M m = counting<T>();
    const M t = transpose(m);
    for (std::size_t r = 0; r < 4; ++r) {
        for (std::size_t c = 0; c < 4; ++c) {
            REQUIRE(t(r, c) == m(c, r));
        }
    }
    REQUIRE(transpose(t) == m);
    REQUIRE(transpose(M::identity()) == M::identity());
    REQUIRE(transpose(matA<T>() * matB<T>()) == transpose(matB<T>()) * transpose(matA<T>()));
    REQUIRE(m + m == m * T{2});
    REQUIRE(T{2} * m == m * T{2});
    REQUIRE(m - m == M::zero());
    REQUIRE(m + M::zero() == m);
    REQUIRE(m - M::zero() == m);
    REQUIRE(M::zero() - m == m * T{-1});
    const M s = m * T{3};
    for (std::size_t i = 0; i < kElements; ++i) {
        REQUIRE(s.data()[i] == T{3} * m.data()[i]);
        REQUIRE((m + t).data()[i] == m.data()[i] + t.data()[i]);
        REQUIRE((m - t).data()[i] == m.data()[i] - t.data()[i]);
    }
}

// ---- Determinant -----------------------------------------------------------------------------

namespace {
// Sign of a permutation of {0,1,2,3} by counting inversions.
int permutationSign(const std::array<int, 4>& p) {
    int inversions = 0;
    for (int i = 0; i < 4; ++i) {
        for (int j = i + 1; j < 4; ++j) {
            if (p[static_cast<std::size_t>(i)] > p[static_cast<std::size_t>(j)]) {
                ++inversions;
            }
        }
    }
    return inversions % 2 == 0 ? 1 : -1;
}

// Matrix with a one at (row, perm[row]).
template <class T>
Matrix4<T> permutationMatrix(const std::array<int, 4>& p) {
    Matrix4<T> m;
    for (std::size_t row = 0; row < 4; ++row) {
        m(row, static_cast<std::size_t>(p[row])) = T{1};
    }
    return m;
}
}  // namespace

TEMPLATE_TEST_CASE("Matrix4: determinant of identity, triangular and permuted matrices (exact)", "[matrix4]", float,
                   double) {
    using T = TestType;
    using M = Matrix4<T>;
    REQUIRE(determinant(M::identity()) == T{1});
    REQUIRE(determinant(M::zero()) == T{0});
    REQUIRE(determinant(M::diagonal({T{2}, T{3}, T{4}, T{5}})) == T{120});
    // Upper triangular with diagonal 2, 3, 4, 5: the product of the diagonal.
    const M upper = M::fromRows({T{2}, T{7}, T{-3}, T{1}}, {T{0}, T{3}, T{5}, T{-2}}, {T{0}, T{0}, T{4}, T{9}},
                                {T{0}, T{0}, T{0}, T{5}});
    REQUIRE(determinant(upper) == T{120});
    REQUIRE(determinant(transpose(upper)) == T{120});  // lower triangular
    // Swapping two rows of the identity flips the sign.
    REQUIRE(determinant(M::fromRows(Vector4<T>::unitY(), Vector4<T>::unitX(), Vector4<T>::unitZ(),
                                    Vector4<T>::unitW())) == T{-1});
    REQUIRE(determinant(M::fromRows(Vector4<T>::unitX(), Vector4<T>::unitY(), Vector4<T>::unitW(),
                                    Vector4<T>::unitZ())) == T{-1});
    // A scalar multiple scales the determinant by s^4.
    REQUIRE(determinant(M::identity() * T{3}) == T{81});
    REQUIRE(determinant(M::identity() * T{-2}) == T{16});
}

TEMPLATE_TEST_CASE("Matrix4: determinant of a general integer matrix with all six terms non-zero (exact)", "[matrix4]",
                   float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    // G = [2 1 3 1; 1 4 2 3; 3 2 5 1; 1 3 1 6]. Hand computation (minors of rows 0-1 and rows 2-3):
    //   s = (7, 1, 5, -10, -1, 7),  c = (7, -2, 17, -13, 9, 29)
    //   s0*c5 = 203, s1*c4 = 9, s2*c3 = -65, s3*c2 = -170, s4*c1 = 2, s5*c0 = 49: all non-zero.
    //   det = 203 - 9 + (-65) + (-170) - 2 + 49 = 6.
    const M g = M::fromRows({T{2}, T{1}, T{3}, T{1}}, {T{1}, T{4}, T{2}, T{3}}, {T{3}, T{2}, T{5}, T{1}},
                            {T{1}, T{3}, T{1}, T{6}});
    REQUIRE(determinant(g) == T{6});
    REQUIRE(determinant(transpose(g)) == T{6});
    // The determinant is multiplicative on exactly representable products.
    const M a = matA<T>();
    const M b = matB<T>();
    REQUIRE(determinant(g * a) == determinant(g) * determinant(a));
    REQUIRE(determinant(a * b) == determinant(a) * determinant(b));
    // Exchanging two rows flips the sign.
    REQUIRE(determinant(M::fromRows(g.row(1), g.row(0), g.row(2), g.row(3))) == T{-6});
    REQUIRE(determinant(M::fromRows(g.row(0), g.row(1), g.row(3), g.row(2))) == T{-6});
}

TEMPLATE_TEST_CASE("Matrix4: determinant of a permutation matrix is its sign; each of the six terms isolated",
                   "[matrix4]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    // All 24 permutation matrices: the determinant is the sign. Each has exactly one non-zero
    // product s_i * c_(5-i), so each sign of the formula is tested through the matching matrix.
    std::array<int, 4> p{0, 1, 2, 3};
    int count = 0;
    do {
        INFO("permutation " << p[0] << p[1] << p[2] << p[3]);
        REQUIRE(determinant(permutationMatrix<T>(p)) == static_cast<T>(permutationSign(p)));
        ++count;
    } while (std::next_permutation(p.begin(), p.end()));
    REQUIRE(count == 24);

    // Named cases, one per term s_i * c_(5-i): ones at (0,p0), (1,p1), (2,p2), (3,p3), with the
    // columns of rows 0-1 equal to the column pair of s_i. The expected value is the product of
    // the hand-evaluated minors times the sign of the term in the formula.
    //   term s0*c5 (+): columns (0,1) | (2,3): identity,                    det +1
    //   term s1*c4 (-): columns (0,2) | (1,3): rows -> columns 0,2,1,3,     det -1
    //   term s2*c3 (+): columns (0,3) | (1,2): rows -> columns 0,3,1,2,     det +1
    //   term s3*c2 (+): columns (1,2) | (0,3): rows -> columns 1,2,0,3,     det +1
    //   term s4*c1 (-): columns (1,3) | (0,2): rows -> columns 1,3,0,2,     det -1
    //   term s5*c0 (+): columns (2,3) | (0,1): rows -> columns 2,3,0,1,     det +1
    struct Term {
        std::array<int, 4> columns;
        int expected;
    };
    const std::array<Term, 6> terms{{{{0, 1, 2, 3}, 1},
                                     {{0, 2, 1, 3}, -1},
                                     {{0, 3, 1, 2}, 1},
                                     {{1, 2, 0, 3}, 1},
                                     {{1, 3, 0, 2}, -1},
                                     {{2, 3, 0, 1}, 1}}};
    for (const Term& term : terms) {
        INFO("columns " << term.columns[0] << term.columns[1] << term.columns[2] << term.columns[3]);
        REQUIRE(determinant(permutationMatrix<T>(term.columns)) == static_cast<T>(term.expected));
    }
    // The cyclic permutation with ones at (0,1), (1,2), (2,3), (3,0) isolates s3*c2 = (1)(-1) and gives -1.
    M cyclic;
    cyclic(0, 1) = T{1};
    cyclic(1, 2) = T{1};
    cyclic(2, 3) = T{1};
    cyclic(3, 0) = T{1};
    REQUIRE(determinant(cyclic) == T{-1});
}

TEMPLATE_TEST_CASE("Matrix4: determinant of a rank-deficient integer matrix is exactly 0", "[matrix4]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    // Row 3 = row 0 + row 1 (rank 3): every minor product cancels in exact integer arithmetic.
    const M rank3 = M::fromRows({T{1}, T{2}, T{3}, T{4}}, {T{5}, T{6}, T{7}, T{8}}, {T{2}, T{0}, T{1}, T{3}},
                                {T{6}, T{8}, T{10}, T{12}});
    REQUIRE(determinant(rank3) == T{0});
    // Rank 1: all rows proportional.
    const M rank1 = M::fromRows({T{1}, T{2}, T{3}, T{4}}, {T{2}, T{4}, T{6}, T{8}}, {T{3}, T{6}, T{9}, T{12}},
                                {T{-1}, T{-2}, T{-3}, T{-4}});
    REQUIRE(determinant(rank1) == T{0});
    // The counting matrix has rank 2.
    REQUIRE(determinant(counting<T>()) == T{0});
}

TEMPLATE_TEST_CASE("Matrix4: determinant of the closure record's matrix X1 is -t, bit-exact", "[matrix4]", float,
                   double) {
    using T = TestType;
    using M = Matrix4<T>;
    // t = 2^-30 (float) or 2^-60 (double). With the fixed order:
    //   s = (0, 1, t, 1, t, 0), c = (0, 1, 1, 1, 1, 0),
    //   det = ((((0*0 - 1*1) + t*1) + 1*1) - t*1) + 0*0.
    // In T, -1 + t rounds to -1 (t is below half an ulp of 1), then + 1 gives 0, then - t gives -t.
    // An implementation that indexes the matrix transposed returns 0 for this input.
    const T t = std::is_same_v<T, float> ? std::ldexp(T{1}, -30) : std::ldexp(T{1}, -60);
    const M x1 = M::fromRows({T{1}, T{1}, T{0}, T{0}}, {T{0}, T{0}, T{1}, t}, {T{1}, T{1}, T{0}, T{0}},
                             {T{0}, T{0}, T{1}, T{1}});
    const T det = determinant(x1);
    REQUIRE(det == -t);
    REQUIRE(std::signbit(det));
    // The transpose is a different matrix (columns of X1 as rows); its determinant is not -t here.
    REQUIRE(determinant(transpose(x1)) == T{0});
}

TEMPLATE_TEST_CASE("Matrix4: determinant overflow and underflow limits are documented, not guaranteed", "[matrix4]",
                   float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    // The unbalanced example: diag(1e20, 1e20, 1e-30, 1e-30) in float has the exact determinant 1e-20,
    // but s0 = inf and c5 = 0, so s0*c5 is NaN. For double the same shape with 1e200 and 1e-300.
    const T big = std::is_same_v<T, float> ? T(1e20) : T(1e200);
    const T small = std::is_same_v<T, float> ? T(1e-30) : T(1e-300);
    REQUIRE(std::isnan(determinant(M::diagonal({big, big, small, small}))));
    // The determinant scales as s^4: a float matrix with entries near 1e-12 has computed determinant 0.
    const T tiny = std::is_same_v<T, float> ? T(1e-12) : T(1e-100);
    REQUIRE(determinant(M::identity() * tiny) == T{0});
    // Overflow to infinity.
    const T huge = std::is_same_v<T, float> ? T(1e12) : T(1e100);
    REQUIRE(std::isinf(determinant(M::identity() * huge)));
    // NaN propagates.
    M m = M::identity();
    m(2, 1) = std::numeric_limits<T>::quiet_NaN();
    REQUIRE(std::isnan(determinant(m)));
}

namespace {
// Literal transcription of the formula of §8.4.4, written from the specification text with a
// separate statement per operation. Test targets are built with contraction off (§10.9).
template <class T>
T referenceDeterminant(const Matrix4<T>& m) {
    const auto minor2x2 = [&m](std::size_t r0, std::size_t r1, std::size_t ci, std::size_t cj) {
        const T left = m(r0, ci) * m(r1, cj);
        const T right = m(r1, ci) * m(r0, cj);
        return left - right;
    };
    const std::array<std::array<std::size_t, 2>, 6> columns{{{0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}}};
    std::array<T, 6> s{};
    std::array<T, 6> c{};
    for (std::size_t i = 0; i < 6; ++i) {
        s[i] = minor2x2(0, 1, columns[i][0], columns[i][1]);
        c[i] = minor2x2(2, 3, columns[i][0], columns[i][1]);
    }
    T det = s[0] * c[5];
    const std::array<T, 5> terms{s[1] * c[4], s[2] * c[3], s[3] * c[2], s[4] * c[1], s[5] * c[0]};
    det -= terms[0];
    det += terms[1];
    det += terms[2];
    det -= terms[3];
    det += terms[4];
    return det;
}

// Elements with full-precision significands, so that almost every operation rounds.
template <class T>
Matrix4<T> randomMatrix(arnsf_test::DeterministicRng& rng) {
    Matrix4<T> m;
    for (std::size_t i = 0; i < kElements; ++i) {
        m.data()[i] = static_cast<T>(rng.uniform(-4.0, 4.0));
    }
    return m;
}
}  // namespace

TEMPLATE_TEST_CASE("Matrix4: determinant follows the fixed evaluation order bit for bit (no reassociation, no FMA)",
                   "[matrix4]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(403U);
    for (int i = 0; i < 2000; ++i) {
        const Matrix4<T> m = randomMatrix<T>(rng);
        REQUIRE(determinant(m) == referenceDeterminant(m));  // exact comparison is intended
    }
}

TEMPLATE_TEST_CASE("Matrix4: M * v sums each row left to right, bit for bit", "[matrix4]", float, double) {
    using T = TestType;
    arnsf_test::DeterministicRng rng(404U);
    for (int i = 0; i < 2000; ++i) {
        const Matrix4<T> m = randomMatrix<T>(rng);
        const Matrix4<T> other = randomMatrix<T>(rng);
        const Vector4<T> v = other.column(0);
        const Vector4<T> actual = m * v;
        const std::array<T, 4> result{actual.x, actual.y, actual.z, actual.w};
        for (std::size_t r = 0; r < 4; ++r) {
            const T p0 = m(r, 0) * v.x;
            const T p1 = m(r, 1) * v.y;
            const T p2 = m(r, 2) * v.z;
            const T p3 = m(r, 3) * v.w;
            T sum = p0 + p1;
            sum += p2;
            sum += p3;
            REQUIRE(result[r] == sum);
        }
        // Column j of A * B is A * B.column(j), exactly.
        const Matrix4<T> product = m * other;
        for (std::size_t j = 0; j < 4; ++j) {
            REQUIRE(product.column(j) == m * other.column(j));
        }
    }
}

TEMPLATE_TEST_CASE("Matrix4: determinant is constexpr", "[matrix4]", float, double) {
    using T = TestType;
    constexpr Matrix4<T> id = Matrix4<T>::identity();
    static_assert(determinant(id) == T{1});
    static_assert(transpose(id) == id);
    static_assert((id * id) == id);
    SUCCEED();
}

// ---- Affine helpers (part 1) ------------------------------------------------------------------

TEMPLATE_TEST_CASE("Matrix4: affine factories, element by element", "[matrix4][affine]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const Matrix3<T> a = Matrix3<T>::fromRows({T{1}, T{2}, T{3}}, {T{4}, T{5}, T{6}}, {T{7}, T{8}, T{9}});
    const Vector3<T> t{T{10}, T{11}, T{12}};
    const M m = M::fromAffine(a, t);
    const M expected = M::fromRows({T{1}, T{2}, T{3}, T{10}}, {T{4}, T{5}, T{6}, T{11}}, {T{7}, T{8}, T{9}, T{12}},
                                   {T{0}, T{0}, T{0}, T{1}});
    REQUIRE(m == expected);
    // Translation is in the last column of m(row, col) and at data()[12..14].
    REQUIRE(m(0, 3) == T{10});
    REQUIRE(m(1, 3) == T{11});
    REQUIRE(m(2, 3) == T{12});
    REQUIRE(m.data()[12] == T{10});
    REQUIRE(m.data()[13] == T{11});
    REQUIRE(m.data()[14] == T{12});
    REQUIRE(m.data()[15] == T{1});
    REQUIRE(m.data()[3] == T{0});  // not in the last row
    REQUIRE(m.data()[7] == T{0});
    REQUIRE(m.data()[11] == T{0});
    REQUIRE(linearPart(m) == a);
    REQUIRE(translationPart(m) == t);

    REQUIRE(M::fromTranslation(t) == M::fromAffine(Matrix3<T>::identity(), t));
    REQUIRE(M::fromTranslation(t) == M::fromRows({T{1}, T{0}, T{0}, T{10}}, {T{0}, T{1}, T{0}, T{11}},
                                                 {T{0}, T{0}, T{1}, T{12}}, {T{0}, T{0}, T{0}, T{1}}));
    REQUIRE(M::fromScale({T{2}, T{-3}, T{0}}) == M::diagonal({T{2}, T{-3}, T{0}, T{1}}));  // zero, negative allowed
    REQUIRE(M::fromAffine(Matrix3<T>::zero(), Vector3<T>::zero()) ==
            M::diagonal({T{0}, T{0}, T{0}, T{1}}));  // any A and t are accepted
}

TEMPLATE_TEST_CASE("Matrix4: fromRotation and fromTransform", "[matrix4][affine]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    const Quaternion<T> q = quarterTurnZ<T>();
    const T tol = epsilons(T{8});
    // 90 degrees about +Z maps x -> y and y -> -x (column vectors): columns (0,1,0), (-1,0,0), (0,0,1).
    const M r = M::fromRotation(q);
    REQUIRE(approxEqual(r,
                        M::fromColumns({T{0}, T{1}, T{0}, T{0}}, {T{-1}, T{0}, T{0}, T{0}}, {T{0}, T{0}, T{1}, T{0}},
                                       Vector4<T>::unitW()),
                        tol, T{0}));
    REQUIRE(isAffine(r));
    REQUIRE(translationPart(r) == Vector3<T>::zero());
    REQUIRE(linearPart(r) == toRotationMatrix(q));
    REQUIRE(M::fromRotation(Quaternion<T>::identity()) == M::identity());

    const Transform<T> tf{q, Vector3<T>{T{3}, T{-4}, T{5}}};
    const M mt = M::fromTransform(tf);
    REQUIRE(linearPart(mt) == toRotationMatrix(q));
    REQUIRE(translationPart(mt) == tf.translation);
    REQUIRE(isAffine(mt));
    REQUIRE(M::fromTransform(Transform<T>::identity()) == M::identity());
}

TEMPLATE_TEST_CASE("Matrix4: isAffine tests the last row exactly", "[matrix4][affine]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    REQUIRE(isAffine(M::identity()));
    REQUIRE_FALSE(isAffine(M::zero()));
    // Rows 0..2 and the translation are irrelevant.
    REQUIRE(isAffine(M::fromAffine(Matrix3<T>::zero(), {static_cast<T>(1e30), T{-2}, T{3}})));
    REQUIRE(isAffine(M::fromTranslation({std::numeric_limits<T>::infinity(), T{0}, T{0}})));
    // A one-ulp change in each of the four last-row elements is detected.
    const T zero = T{0};
    const T one = T{1};
    for (std::size_t col = 0; col < 4; ++col) {
        INFO("last-row element " << col);
        M up = M::identity();
        up(3, col) = std::nextafter(col == 3 ? one : zero, T{2});
        REQUIRE_FALSE(isAffine(up));
        M down = M::identity();
        down(3, col) = std::nextafter(col == 3 ? one : zero, T{-2});
        REQUIRE_FALSE(isAffine(down));
    }
    // A last row of (-0, 0, 0, 1) is affine (IEEE ==).
    M negZero = M::identity();
    negZero(3, 0) = -T{0};
    REQUIRE(std::signbit(negZero(3, 0)));
    REQUIRE(isAffine(negZero));
    // NaN is not affine.
    M nanRow = M::identity();
    nanRow(3, 2) = std::numeric_limits<T>::quiet_NaN();
    REQUIRE_FALSE(isAffine(nanRow));
}

TEMPLATE_TEST_CASE("Matrix4: linearPart and translationPart on a non-trivial matrix", "[matrix4][affine]", float,
                   double) {
    using T = TestType;
    const Matrix4<T> m = counting<T>();  // not affine: the parts are defined for any m
    REQUIRE(linearPart(m) == Matrix3<T>::fromRows({T{1}, T{2}, T{3}}, {T{5}, T{6}, T{7}}, {T{9}, T{10}, T{11}}));
    REQUIRE(translationPart(m) == Vector3<T>{T{4}, T{8}, T{12}});
    // The last row never takes part.
    Matrix4<T> n = m;
    n.setColumn(3, Vector4<T>{T{4}, T{8}, T{12}, T{-99}});
    REQUIRE(translationPart(n) == translationPart(m));
}

TEMPLATE_TEST_CASE("Matrix4: composition order T * R * S scales first, then rotates, then translates",
                   "[matrix4][affine]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    using V3 = Vector3<T>;
    const M translate = M::fromTranslation({T{10}, T{0}, T{0}});
    const M rotate = M::fromRotation(quarterTurnZ<T>());
    const M scale = M::fromScale({T{2}, T{1}, T{1}});
    // Results reach magnitude 11, and the rotation elements come from a rounded half-angle
    // (a few eps each), so an absolute 64 eps is a justified check (not a bound).
    const T tol = epsilons(T{64});
    const V3 p{T{1}, T{0}, T{0}};
    // scale: (2,0,0); rotate +90 degrees about Z: (0,2,0); translate: (10,2,0).
    const M trs = translate * rotate * scale;
    REQUIRE(isAffine(trs));
    REQUIRE(approxEqual(transformPoint(trs, p), V3{T{10}, T{2}, T{0}}, tol, T{0}));
    // The reversed order gives a different point: translate (11,0,0), rotate (0,11,0), scale (0,11,0).
    const M srt = scale * rotate * translate;
    REQUIRE(approxEqual(transformPoint(srt, p), V3{T{0}, T{11}, T{0}}, tol, T{0}));
    // Directions ignore the translation.
    REQUIRE(approxEqual(transformDirection(trs, p), V3{T{0}, T{2}, T{0}}, tol, T{0}));
    // transformPoint equals M * (p, 1) on the first three components.
    const Vector4<T> hom = trs * Vector4<T>{p.x, p.y, p.z, T{1}};
    REQUIRE(hom.x == transformPoint(trs, p).x);
    REQUIRE(hom.y == transformPoint(trs, p).y);
    REQUIRE(hom.z == transformPoint(trs, p).z);
    REQUIRE(hom.w == T{1});
}

TEMPLATE_TEST_CASE("Matrix4: isAffine holds on products of finite factories (property)", "[matrix4][affine]", float,
                   double) {
    using T = TestType;
    using M = Matrix4<T>;
    arnsf_test::DeterministicRng rng(401U);
    for (int i = 0; i < 200; ++i) {
        const M product =
            M::fromTranslation(arnsf_test::randomVector<T>(rng, 100.0)) *
            M::fromRotation(arnsf_test::randomUnitQuaternion<T>(rng)) *
            M::fromScale({static_cast<T>(rng.uniform(-3.0, 3.0)), static_cast<T>(rng.uniform(-3.0, 3.0)), T{0}});
        REQUIRE(isAffine(product));
        REQUIRE(isFinite(product));
    }
}

TEMPLATE_TEST_CASE("Matrix4: transformPoint(fromTransform(T), p) == T.apply(p) and products (property)",
                   "[matrix4][affine]", float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    arnsf_test::DeterministicRng rng(402U);
    for (int i = 0; i < 500; ++i) {
        const Transform<T> t1{arnsf_test::randomUnitQuaternion<T>(rng), arnsf_test::randomVector<T>(rng, 10.0)};
        const Transform<T> t2{arnsf_test::randomUnitQuaternion<T>(rng), arnsf_test::randomVector<T>(rng, 10.0)};
        const Vector3<T> p = arnsf_test::randomVector<T>(rng, 10.0);
        // As in test_conventions.cpp: magnitudes stay below ~30, and each side accumulates O(10)
        // roundings: 64 eps * 30 absolute (a justified check, not a bound).
        const T tol = epsilons(T{64}) * T{30};
        REQUIRE(approxEqual(transformPoint(M::fromTransform(t1), p), t1.apply(p), tol, T{0}));
        REQUIRE(approxEqual(transformDirection(M::fromTransform(t1), p), t1.rotate(p), tol, T{0}));
        REQUIRE(approxEqual(M::fromTransform(t1 * t2), M::fromTransform(t1) * M::fromTransform(t2), tol, T{0}));
    }
}

TEMPLATE_TEST_CASE("Matrix4: transformDirection ignores the translation, even a non-finite one", "[matrix4][affine]",
                   float, double) {
    using T = TestType;
    using M = Matrix4<T>;
    using V3 = Vector3<T>;
    const T inf = std::numeric_limits<T>::infinity();
    const T nan = std::numeric_limits<T>::quiet_NaN();
    const V3 x{T{1}, T{0}, T{0}};
    REQUIRE(transformDirection(M::fromTranslation({inf, T{0}, T{0}}), x) == x);  // (1, 0, 0), not NaN
    REQUIRE(transformDirection(M::fromTranslation({nan, -inf, inf}), x) == x);
    // The linear part acts: A * v is the Matrix3 product.
    const Matrix3<T> a = Matrix3<T>::fromRows({T{1}, T{2}, T{3}}, {T{4}, T{5}, T{6}}, {T{7}, T{8}, T{9}});
    const V3 v{T{1}, T{-1}, T{2}};
    REQUIRE(transformDirection(M::fromAffine(a, {nan, nan, nan}), v) == a * v);
    REQUIRE(a * v == V3{T{5}, T{11}, T{17}});
    // transformPoint adds the translation: (5, 11, 17) + (1, 2, 3).
    REQUIRE(transformPoint(M::fromAffine(a, {T{1}, T{2}, T{3}}), v) == V3{T{6}, T{13}, T{20}});
    // A non-finite translation does affect a point.
    REQUIRE(std::isinf(transformPoint(M::fromTranslation({inf, T{0}, T{0}}), x).x));
}

// ---- Level 0: inactive assertions ---------------------------------------------------------------

#if ARNSF_ASSERT_LEVEL == 0
TEMPLATE_TEST_CASE("Level 0: non-affine input and non-unit quaternions give the formula values", "[matrix4]", float,
                   double) {
    using T = TestType;
    using M = Matrix4<T>;
    // With assertions off, the formulas A*p + t and A*v are evaluated and the last row is ignored.
    const M m = M::fromRows({T{1}, T{0}, T{0}, T{5}}, {T{0}, T{1}, T{0}, T{6}}, {T{0}, T{0}, T{1}, T{7}},
                            {T{9}, T{9}, T{9}, T{9}});
    REQUIRE_FALSE(isAffine(m));
    REQUIRE(transformPoint(m, Vector3<T>{T{1}, T{2}, T{3}}) == Vector3<T>{T{6}, T{8}, T{10}});
    REQUIRE(transformDirection(m, Vector3<T>{T{1}, T{2}, T{3}}) == Vector3<T>{T{1}, T{2}, T{3}});
    // No normalization: the non-unit quaternion (0, 0, 2, 0) gives the formula's matrix
    // 1 - 2*(yy + zz) = 1 - 2*4 = -7 at (0,0) and (1,1), 1 at (2,2); a unit quaternion would give -1.
    const M scaled = M::fromRotation(Quaternion<T>::fromXYZW(T{0}, T{0}, T{2}, T{0}));
    REQUIRE(scaled(0, 0) == T{-7});
    REQUIRE(scaled(1, 1) == T{-7});
    REQUIRE(scaled(2, 2) == T{1});
}
#endif
