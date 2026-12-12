// SPDX-License-Identifier: Apache-2.0
//
// Host-style consumer of arnsf::core and arnsf::math via add_subdirectory
// (M0-AC-06) that also checks configuration propagation (M0-AC-08).

#include <arnsf/core/config.hpp>
#include <arnsf/core/error.hpp>
#include <arnsf/core/handle_table.hpp>
#include <arnsf/core/log.hpp>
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

    ARNSF_LOG(arnsf::core::LogLevel::Info, "consumer: {} failure(s)", failures);
    return failures == 0 ? 0 : 1;
}
