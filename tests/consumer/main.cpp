// SPDX-License-Identifier: Apache-2.0
//
// Host-style consumer of arnsf::core, arnsf::math and arnsf::geometry via add_subdirectory
// (M0-AC-06) that also checks configuration propagation (M0-AC-08).

#include <arnsf/core/config.hpp>
#include <arnsf/core/error.hpp>
#include <arnsf/core/handle_table.hpp>
#include <arnsf/core/log.hpp>
#include <arnsf/geometry/box.hpp>
#include <arnsf/geometry/capsule.hpp>
#include <arnsf/geometry/fp_model.hpp>
#include <arnsf/geometry/intersection.hpp>
#include <arnsf/geometry/line.hpp>
#include <arnsf/geometry/ray.hpp>
#include <arnsf/geometry/segment.hpp>
#include <arnsf/geometry/sphere.hpp>
#include <arnsf/geometry/triangle.hpp>
#include <arnsf/math/euler.hpp>
#include <arnsf/math/matrix4.hpp>
#include <arnsf/math/transform.hpp>
#include <arnsf/math/vector2.hpp>
#include <arnsf/math/vector4.hpp>

#include <cstdio>
#include <numbers>
#include <string_view>

namespace {
struct EntityTag {};
}  // namespace

int main() {
    int failures = 0;

    // Configuration propagation: this TU sees the values arnsf_core was built with,
    // and the default level follows the configuration (Debug 2, otherwise 0).
    constexpr std::string_view config = ARNSF_CONSUMER_CONFIG_NAME;
    const int expectedLevel = config == "Debug" ? 2 : 0;
    std::printf("consumer: configuration=%s ARNSF_ASSERT_LEVEL=%d (arnsf_core: %d)\n", ARNSF_CONSUMER_CONFIG_NAME,
                ARNSF_ASSERT_LEVEL, arnsf::core::detail::compiledAssertLevel());
    if (ARNSF_ASSERT_LEVEL != arnsf::core::detail::compiledAssertLevel() || ARNSF_ASSERT_LEVEL != expectedLevel) {
        std::printf("consumer: FAILURE: unexpected assertion level\n");
        ++failures;
    }

    // Use the public API as a host would.
    arnsf::core::HandleTable<EntityTag> entities;
    const auto entity = entities.allocate();
    if (!entity.has_value() || !entities.isValid(*entity)) {
        std::printf("consumer: FAILURE: handle table\n");
        ++failures;
    }

    const arnsf::math::Transformd bodyToWorld{
        arnsf::math::Quaterniond::fromAxisAngle(arnsf::math::Vector3d::unitZ(), std::numbers::pi / 2.0),
        arnsf::math::Vector3d{1.0, 2.0, 3.0}};
    const auto p = bodyToWorld.apply(arnsf::math::Vector3d::unitX());
    if (!arnsf::math::approxEqual(p, arnsf::math::Vector3d{1.0, 3.0, 3.0}, 1e-12, 0.0)) {
        std::printf("consumer: FAILURE: transform\n");
        ++failures;
    }

    // Stage 2 math types.
    const arnsf::math::Vector2d v2{3.0, 4.0};
    const arnsf::math::Vector4d v4{1.0, 2.0, 2.0, 4.0};
    const auto order = arnsf::math::EulerOrder::IntrinsicXYZ;
    const auto q = arnsf::math::quaternionFromEuler(order, arnsf::math::EulerAnglesd{0.1, 0.2, 0.3});
    const auto back = arnsf::math::eulerFromQuaternion(order, q);
    if (arnsf::math::length(v2) != 5.0 || arnsf::math::length(v4) != 5.0 ||
        !arnsf::math::sameRotation(q, arnsf::math::quaternionFromEuler(order, back), 1e-12)) {
        std::printf("consumer: FAILURE: Vector2, Vector4 or Euler angles\n");
        ++failures;
    }

    const auto v2Unit = arnsf::math::tryNormalize(v2);
    const auto v4Unit = arnsf::math::tryNormalize(v4);
    if (!v2Unit.has_value() || !arnsf::math::approxEqual(*v2Unit, arnsf::math::Vector2d{0.6, 0.8}, 1e-15, 0.0) ||
        !arnsf::math::approxEqual(arnsf::math::normalize(v2), arnsf::math::Vector2d{0.6, 0.8}, 1e-15, 0.0) ||
        arnsf::math::cross(arnsf::math::Vector2d::unitX(), arnsf::math::Vector2d::unitY()) != 1.0 ||
        !v4Unit.has_value() ||
        !arnsf::math::approxEqual(arnsf::math::normalize(v4), arnsf::math::Vector4d{0.2, 0.4, 0.4, 0.8}, 1e-15, 0.0) ||
        !arnsf::math::approxEqual(*v4Unit, arnsf::math::Vector4d{0.2, 0.4, 0.4, 0.8}, 1e-15, 0.0) ||
        arnsf::math::dot(v4, v4) != 25.0) {
        std::printf("consumer: FAILURE: Vector2 or Vector4 operations\n");
        ++failures;
    }

    const auto m4 = arnsf::math::Matrix4d::fromTransform(bodyToWorld);
    if (!arnsf::math::isAffine(m4) ||
        !arnsf::math::approxEqual(arnsf::math::transformPoint(m4, arnsf::math::Vector3d::unitX()), p, 1e-12, 0.0) ||
        arnsf::math::determinant(arnsf::math::Matrix4d::diagonal({2.0, 3.0, 4.0, 5.0})) != 120.0) {
        std::printf("consumer: FAILURE: Matrix4\n");
        ++failures;
    }

    const auto m4Inverse = arnsf::math::tryInverse(m4);
    const auto m4Affine = arnsf::math::tryAffineInverse(m4);
    if (!m4Inverse.has_value() || !m4Affine.has_value() ||
        !arnsf::math::approxEqual(*m4Inverse * m4, arnsf::math::Matrix4d::identity(), 1e-12, 0.0) ||
        !arnsf::math::approxEqual(*m4Affine, *m4Inverse, 1e-12, 0.0) ||
        !arnsf::math::approxEqual(arnsf::math::inverse(m4), *m4Inverse, 1e-12, 0.0)) {
        std::printf("consumer: FAILURE: Matrix4 inversion\n");
        ++failures;
    }

    // Matrix4 construction, parts and products.
    using arnsf::math::Matrix3d;
    using arnsf::math::Matrix4d;
    using arnsf::math::Vector3d;
    using arnsf::math::Vector4d;
    const auto linear = Matrix3d::fromColumns({2.0, 1.0, 0.0}, {0.0, 3.0, 0.0}, {0.0, 0.0, 4.0});
    const Vector3d offset{1.0, 2.0, 3.0};
    const auto affine = Matrix4d::fromAffine(linear, offset);
    const Vector4d a0{1.0, 2.0, 3.0, 4.0};
    const Vector4d a1{5.0, 6.0, 7.0, 8.0};
    const Vector4d a2{9.0, 10.0, 11.0, 12.0};
    const Vector4d a3{13.0, 14.0, 15.0, 16.0};
    const auto byColumns = Matrix4d::fromColumns(a0, a1, a2, a3);
    const auto byRows = Matrix4d::fromRows(a0, a1, a2, a3);
    if (arnsf::math::linearPart(affine) != linear || arnsf::math::translationPart(affine) != offset ||
        Matrix4d::fromTranslation(offset) != Matrix4d::fromAffine(Matrix3d::identity(), offset) ||
        Matrix4d::fromScale(offset) != Matrix4d::diagonal({1.0, 2.0, 3.0, 1.0}) ||
        !arnsf::math::approxEqual(
            arnsf::math::transformDirection(Matrix4d::fromRotation(bodyToWorld.rotation), Vector3d::unitX()),
            Vector3d::unitY(), 1e-12, 0.0) ||
        arnsf::math::transformDirection(affine, Vector3d{1.0, 1.0, 1.0}) != Vector3d{2.0, 4.0, 4.0} ||
        affine * Vector4d{1.0, 1.0, 1.0, 1.0} != Vector4d{3.0, 6.0, 7.0, 1.0} || byColumns.column(1) != a1 ||
        byRows.row(1) != a1 || arnsf::math::transpose(byColumns) != byRows) {
        std::printf("consumer: FAILURE: Matrix4 construction, parts or products\n");
        ++failures;
    }

    // Geometry: the compiled library links.
    if (arnsf::geometry::detail::compiledFltEvalMethod() != 0) {
        std::printf("consumer: FAILURE: geometry\n");
        ++failures;
    }

    // Geometry primitives: construction and rigid transformation.
    namespace geometry = arnsf::geometry;
    const auto line = geometry::Lined::tryNormalizing({}, {2.0, 0.0, 0.0});
    const auto ray = geometry::Rayf::tryFromPoints({}, {0.0F, 0.0F, 3.0F});
    const auto sphere = geometry::Sphered::tryFromCenterRadius(arnsf::math::Vector3d::unitX(), 2.0);
    const auto box = geometry::Boxd::tryFromPoseHalfExtents(bodyToWorld, {1.0, 2.0, 3.0});
    const auto capsule = geometry::Capsuled::tryFromSegmentRadius({{}, arnsf::math::Vector3d::unitX()}, 1.0);
    const geometry::Triangled triangle{{}, arnsf::math::Vector3d::unitX(), arnsf::math::Vector3d::unitY()};
    if (!line || !ray || !sphere || !box || !capsule || !geometry::isValid(triangle) ||
        !arnsf::math::approxEqual(geometry::transformed(bodyToWorld, *line).direction(), arnsf::math::Vector3d::unitY(),
                                  1e-12, 0.0) ||
        !arnsf::math::approxEqual(geometry::transformed(arnsf::math::Transformf{}, *ray).direction(),
                                  arnsf::math::Vector3f::unitZ(), 1e-6F, 0.0F) ||
        !arnsf::math::approxEqual(geometry::transformed(bodyToWorld, *sphere).center(), p, 1e-12, 0.0) ||
        geometry::transformed(bodyToWorld, *box).halfExtents() != box->halfExtents() ||
        geometry::transformed(bodyToWorld, *capsule).radius() != 1.0 ||
        !geometry::isValid(geometry::transformed(bodyToWorld, triangle)) ||
        !geometry::isValid(geometry::transformed(bodyToWorld, geometry::Segmentd{}))) {
        std::printf("consumer: FAILURE: geometry primitives\n");
        ++failures;
    }

    // Geometry intersections (compiled).
    const auto wall = geometry::Planed::tryFromNormalDistance(arnsf::math::Vector3d::unitX(), 2.0);
    if (!line || !wall) {
        std::printf("consumer: FAILURE: geometry primitives for intersections\n");
        ++failures;
    } else {
        const auto crossing = geometry::intersect(*line, *wall);
        const auto corner = geometry::intersect(*wall, geometry::Planed{});
        const auto* const hit = std::get_if<geometry::ParametricPoint<double>>(&crossing);
        if (hit == nullptr || hit->t != 2.0 || !std::holds_alternative<geometry::Lined>(corner)) {
            std::printf("consumer: FAILURE: geometry intersections\n");
            ++failures;
        }
        const geometry::Triangled floor{{}, arnsf::math::Vector3d::unitX(), arnsf::math::Vector3d::unitY()};
        const auto drop = geometry::intersect(geometry::Segmentd{{0.25, 0.25, 1.0}, {0.25, 0.25, -1.0}}, floor);
        const auto* const landed = std::get_if<geometry::TriangleHit<double>>(&drop);
        // The default ray runs from the origin along the edge on +X.
        const auto edge = geometry::intersect(geometry::Rayd{}, floor);
        if (landed == nullptr || landed->t != 0.5 ||
            !std::holds_alternative<geometry::CoplanarIntersection<double>>(edge)) {
            std::printf("consumer: FAILURE: geometry triangle intersections\n");
            ++failures;
        }
    }

    // Geometry point queries.
    const arnsf::math::Vector3d query{5.0, 0.0, 0.0};
    const arnsf::math::Vector3f queryF{5.0F, 0.0F, 0.0F};
    const geometry::Segmentd axis{{}, arnsf::math::Vector3d::unitX()};
    if (!line || !ray || !sphere || !box || !capsule) {
        std::printf("consumer: FAILURE: geometry primitives for queries\n");
        ++failures;
    } else {
        const geometry::PointOnLined onLine = geometry::closestPoint(*line, query);
        if (onLine.t != 5.0 || geometry::distance(*line, query) != 0.0 ||
            geometry::closestPoint(*ray, queryF).t != 0.0F || geometry::distance(*ray, queryF) != 5.0F ||
            geometry::closestPoint(axis, query).t != 1.0 || geometry::distance(axis, query) != 4.0 ||
            geometry::signedDistance(*sphere, query) != 2.0 || geometry::distance(*sphere, query) != 2.0 ||
            geometry::closestPoint(*sphere, query).x != 3.0 || geometry::contains(*sphere, query) ||
            !geometry::contains(*sphere, query, 2.0) || geometry::signedDistance(*capsule, query) != 3.0 ||
            geometry::distance(*capsule, query) != 3.0 || geometry::closestPoint(*capsule, query).x != 2.0 ||
            geometry::contains(*capsule, query) || !geometry::contains(*capsule, query, 3.0) ||
            geometry::contains(*box, query) || !(geometry::signedDistance(*box, query) > 0.0) ||
            !(geometry::distance(*box, query) > 0.0) ||
            !geometry::contains(*box, geometry::closestPoint(*box, query), 1e-12)) {
            std::printf("consumer: FAILURE: geometry point queries\n");
            ++failures;
        }
    }

    // Geometry triangle queries: the compiled procedures link for both scalar types.
    const geometry::Trianglef triangleF{{}, arnsf::math::Vector3f::unitX(), arnsf::math::Vector3f::unitY()};
    const auto weights = geometry::tryBarycentric(triangle, {0.25, 0.25, 1.0});
    if (!weights || weights->v != 0.25 || geometry::closestPoint(triangle, query).barycentric.v != 1.0 ||
        geometry::distance(triangle, query) != 4.0 || !geometry::tryBarycentric(triangleF, {}) ||
        geometry::closestPoint(triangleF, queryF).point != arnsf::math::Vector3f::unitX() ||
        geometry::distance(triangleF, queryF) != 4.0F || geometry::flipped(triangle).b != triangle.c) {
        std::printf("consumer: FAILURE: geometry triangle queries\n");
        ++failures;
    }

    ARNSF_LOG(arnsf::core::LogLevel::Info, "consumer: {} failure(s)", failures);
    return failures == 0 ? 0 : 1;
}
