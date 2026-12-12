// SPDX-License-Identifier: Apache-2.0
//
// No-exceptions smoke test (TECHNICAL_SPECIFICATION §6.5, M0-AC-09).
// Exercises every M0 public API path with plain checks and no test framework.
// Returns 0 only if every check passes.

#include <arnsf/core/assert.hpp>
#include <arnsf/core/error.hpp>
#include <arnsf/core/handle.hpp>
#include <arnsf/core/handle_table.hpp>
#include <arnsf/core/log.hpp>
#include <arnsf/core/types.hpp>
#include <arnsf/geometry/box.hpp>
#include <arnsf/geometry/capsule.hpp>
#include <arnsf/geometry/fp_model.hpp>
#include <arnsf/geometry/line.hpp>
#include <arnsf/geometry/ray.hpp>
#include <arnsf/geometry/segment.hpp>
#include <arnsf/geometry/sphere.hpp>
#include <arnsf/geometry/triangle.hpp>
#include <arnsf/math/euler.hpp>
#include <arnsf/math/matrix3.hpp>
#include <arnsf/math/matrix4.hpp>
#include <arnsf/math/quaternion.hpp>
#include <arnsf/math/scalar.hpp>
#include <arnsf/math/transform.hpp>
#include <arnsf/math/vector2.hpp>
#include <arnsf/math/vector3.hpp>
#include <arnsf/math/vector4.hpp>

#include <cstdio>
#include <numbers>
#include <string_view>
#include <type_traits>

namespace {

int g_failures = 0;

void check(bool condition, const char* what) {
    if (!condition) {
        ++g_failures;
        std::fprintf(stderr, "SMOKE FAILURE: %s\n", what);
    }
}

int g_sinkCalls = 0;
void countingSink(arnsf::core::LogLevel, std::string_view message, void*) noexcept {
    if (!message.empty()) {
        ++g_sinkCalls;
    }
}

int g_evaluated = 0;
int sideEffect() {
    ++g_evaluated;
    return 1;
}

arnsf::core::Result<int> mayFail(bool fail) {
    if (fail) {
        return std::unexpected(arnsf::core::Error{arnsf::core::ErrorCode::OutOfRange, 0, 7, "out of range"});
    }
    return 5;
}

struct SmokeTag {};

}  // namespace

int main() {
    using namespace arnsf;

    // Configuration and assertions (a passing assertion only).
    check(core::detail::compiledAssertLevel() == ARNSF_ASSERT_LEVEL, "config: assert level propagated");
    ARNSF_ASSERT(1 + 1 == 2);
    static_assert(std::is_same_v<core::Real, double>);

    // Result success and failure.
    const auto ok = mayFail(false);
    const auto failed = mayFail(true);
    check(ok.has_value() && *ok == 5, "result: success value");
    check(!failed.has_value() && failed.error().code == core::ErrorCode::OutOfRange && failed.error().context == 7,
          "result: failure error");

    // HandleTable: allocate, release, stale detection, reuse, capacity.
    core::HandleTable<SmokeTag> table(2);
    const auto h1 = table.allocate();
    const auto h2 = table.allocate();
    const auto h3 = table.allocate();
    check(h1.has_value() && h2.has_value(), "handles: allocate");
    check(!h3.has_value() && h3.error().code == core::ErrorCode::CapacityExceeded, "handles: capacity");
    check(table.isValid(*h1) && table.release(*h1).has_value(), "handles: release");
    check(!table.isValid(*h1), "handles: stale after release");
    const auto again = table.release(*h1);
    check(!again.has_value() && again.error().code == core::ErrorCode::StaleHandle, "handles: stale release");
    const auto h4 = table.allocate();
    check(h4.has_value() && h4->index == h1->index && h4->generation == h1->generation + 1, "handles: reuse");
    check(!table.isValid(core::Handle<SmokeTag>{}), "handles: default invalid");

    // Logging: enabled and disabled levels.
    core::setLogSink(&countingSink, nullptr);
    core::setLogLevel(core::LogLevel::Warn);
    ARNSF_LOG(core::LogLevel::Info, "disabled {}", sideEffect());
    ARNSF_LOG(core::LogLevel::Error, "enabled {}", sideEffect());
    core::setLogSink(nullptr, nullptr);
    core::setLogLevel(core::LogLevel::Info);
    check(g_evaluated == 1 && g_sinkCalls == 1, "log: level filtering and sink");

    // Math core.
    using math::Vector3d;
    const auto q = math::Quaterniond::fromAxisAngle(Vector3d::unitZ(), std::numbers::pi / 2.0);
    check(math::approxEqual(math::rotate(q, Vector3d::unitX()), Vector3d::unitY(), 1e-12, 0.0),
          "math: +X rotated about +Z by pi/2 is +Y");
    check(math::sameRotation(q, -q, 0.0), "math: q and -q are the same rotation");
    const auto r = math::toRotationMatrix(q);
    check(math::approxEqual(r(0, 1), -1.0, 1e-12, 0.0) && r.data()[3] == r(0, 1), "math: matrix layout");
    const auto inv = math::tryInverse(r);
    check(inv.has_value() && math::approxEqual(*inv * r, math::Matrix3d::identity(), 1e-12, 0.0), "math: tryInverse");
    check(!math::tryInverse(math::Matrix3d::zero()).has_value(), "math: singular rejected");
    check(!math::tryNormalize(Vector3d::zero()).has_value(), "math: tryNormalize zero");
    const math::Transformd t{q, Vector3d{1.0, 0.0, 0.0}};
    check(math::approxEqual((math::inverse(t) * t).translation, Vector3d::zero(), 1e-12, 0.0),
          "math: transform inverse");
    check(math::slerp(q, math::Quaterniond::identity(), 0.0) == q, "math: slerp t=0");

    // Vector2, Vector4 and Euler angles (stage 2).
    const math::Vector2d v2{3.0, 4.0};
    check(math::length(v2) == 5.0 && math::cross(math::Vector2d::unitX(), math::Vector2d::unitY()) == 1.0,
          "math: Vector2 length and cross");
    check(!math::tryNormalize(math::Vector2d::zero()).has_value(), "math: Vector2 tryNormalize zero");
    const math::Vector4d v4{1.0, 2.0, 2.0, 4.0};
    check(math::length(v4) == 5.0 && math::normalize(v4) == math::Vector4d{0.2, 0.4, 0.4, 0.8},
          "math: Vector4 length and normalize");
    const auto v2Unit = math::tryNormalize(v2);
    check(v2Unit.has_value() && math::approxEqual(*v2Unit, math::Vector2d{0.6, 0.8}, 1e-15, 0.0) &&
              math::approxEqual(math::normalize(v2), math::Vector2d{0.6, 0.8}, 1e-15, 0.0),
          "math: Vector2 normalize and tryNormalize");
    const auto v4Unit = math::tryNormalize(v4);
    check(v4Unit.has_value() && math::approxEqual(*v4Unit, math::Vector4d{0.2, 0.4, 0.4, 0.8}, 1e-15, 0.0) &&
              math::dot(v4, v4) == 25.0,
          "math: Vector4 tryNormalize and dot");
    const math::EulerAnglesd angles{0.3, 0.4, 0.5};
    const auto eulerOrder = math::EulerOrder::ExtrinsicZYX;
    const auto fromAngles = math::quaternionFromEuler(eulerOrder, angles);
    check(math::sameRotation(fromAngles,
                             math::quaternionFromEuler(eulerOrder, math::eulerFromQuaternion(eulerOrder, fromAngles)),
                             1e-12),
          "math: Euler round trip");
    const auto lock =
        math::eulerFromQuaternion(math::EulerOrder::IntrinsicZXY,
                                  math::quaternionFromEuler(math::EulerOrder::IntrinsicZXY,
                                                            math::EulerAnglesd{0.7, -std::numbers::pi / 2.0, -0.4}));
    check(lock.third == 0.0 && lock.second == -std::numbers::pi / 2.0, "math: Euler gimbal lock snaps");

    // Matrix4 part 1 (stage 2).
    const auto m4 = math::Matrix4d::fromTransform(t);
    check(math::isAffine(m4) &&
              math::approxEqual(math::transformPoint(m4, Vector3d::unitX()), t.apply(Vector3d::unitX()), 1e-12, 0.0),
          "math: Matrix4 fromTransform and transformPoint");
    check(math::determinant(math::Matrix4d::diagonal({2.0, 3.0, 4.0, 5.0})) == 120.0, "math: Matrix4 determinant");

    const auto m4Inverse = math::tryInverse(m4);
    const auto m4Affine = math::tryAffineInverse(m4);
    check(m4Inverse.has_value() && m4Affine.has_value() &&
              math::approxEqual(*m4Inverse * m4, math::Matrix4d::identity(), 1e-12, 0.0) &&
              math::approxEqual(*m4Affine, *m4Inverse, 1e-12, 0.0) &&
              math::approxEqual(math::inverse(m4), *m4Inverse, 1e-12, 0.0),
          "math: Matrix4 inversion");
    check(!math::tryInverse(math::Matrix4d::zero()).has_value(), "math: Matrix4 zero matrix rejected");

    // Matrix4 construction, parts and products (stage 2).
    const auto linear = math::Matrix3d::fromColumns({2.0, 1.0, 0.0}, {0.0, 3.0, 0.0}, {0.0, 0.0, 4.0});
    const Vector3d offset{1.0, 2.0, 3.0};
    const auto affine = math::Matrix4d::fromAffine(linear, offset);
    check(math::linearPart(affine) == linear && math::translationPart(affine) == offset,
          "math: Matrix4 fromAffine, linearPart and translationPart");
    check(math::Matrix4d::fromTranslation(offset) == math::Matrix4d::fromAffine(math::Matrix3d::identity(), offset) &&
              math::Matrix4d::fromScale(offset) == math::Matrix4d::diagonal({1.0, 2.0, 3.0, 1.0}),
          "math: Matrix4 fromTranslation and fromScale");
    check(math::approxEqual(math::transformDirection(math::Matrix4d::fromRotation(q), Vector3d::unitX()),
                            Vector3d::unitY(), 1e-12, 0.0),
          "math: Matrix4 fromRotation");
    check(math::transformDirection(affine, Vector3d{1.0, 1.0, 1.0}) == Vector3d{2.0, 4.0, 4.0},
          "math: Matrix4 transformDirection ignores translation");
    check(affine * math::Vector4d{1.0, 1.0, 1.0, 1.0} == math::Vector4d{3.0, 6.0, 7.0, 1.0},
          "math: Matrix4 times Vector4");
    const math::Vector4d a0{1.0, 2.0, 3.0, 4.0};
    const math::Vector4d a1{5.0, 6.0, 7.0, 8.0};
    const math::Vector4d a2{9.0, 10.0, 11.0, 12.0};
    const math::Vector4d a3{13.0, 14.0, 15.0, 16.0};
    const auto byColumns = math::Matrix4d::fromColumns(a0, a1, a2, a3);
    const auto byRows = math::Matrix4d::fromRows(a0, a1, a2, a3);
    check(byColumns.column(1) == a1 && byRows.row(1) == a1 && math::transpose(byColumns) == byRows,
          "math: Matrix4 fromColumns, fromRows and transpose");

    // Geometry (stage 2): the compiled library links; primitives and transformed.
    check(geometry::detail::compiledFltEvalMethod() == 0, "geometry: library linked");
    const math::Transformd identity{};
    const auto line = geometry::Lined::tryNormalizing({}, {0.0, 0.0, 2.0});
    const auto ray = geometry::Rayd::tryFromPoints({}, {0.0, 3.0, 0.0});
    const auto sphere = geometry::Sphered::tryFromCenterRadius({}, 1.0);
    const auto box = geometry::Boxd::tryFromPoseHalfExtents(identity, {1.0, 1.0, 1.0});
    const auto capsule = geometry::Capsuled::tryFromSegmentRadius({}, 1.0);
    check(line && ray && sphere && box && capsule, "geometry: factories");
    if (line && ray && sphere && box && capsule) {
        check(geometry::transformed(identity, *line) == *line && geometry::transformed(identity, *ray) == *ray &&
                  geometry::transformed(identity, *sphere) == *sphere &&
                  geometry::transformed(identity, *box) == *box &&
                  geometry::transformed(identity, *capsule) == *capsule &&
                  geometry::isValid(geometry::transformed(identity, geometry::Segmentd{})) &&
                  geometry::isValid(geometry::transformed(identity, geometry::Triangled{})),
              "geometry: identity transform of exact primitives");
    }

    if (g_failures == 0) {
        std::fprintf(stdout, "arnsf smoke: all checks passed\n");
        return 0;
    }
    std::fprintf(stderr, "arnsf smoke: %d check(s) failed\n", g_failures);
    return 1;
}
