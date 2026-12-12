// SPDX-License-Identifier: Apache-2.0
//
// Micro-benchmarks of math operations (ROADMAP M0-AC-22 and the Stage 2 math types, §8.4.7).
// Results are a baseline only; no performance target is implied (TECHNICAL_SPECIFICATION §9.1).

#include <arnsf/math/euler.hpp>
#include <arnsf/math/matrix3.hpp>
#include <arnsf/math/matrix4.hpp>
#include <arnsf/math/quaternion.hpp>
#include <arnsf/math/transform.hpp>
#include <arnsf/math/vector2.hpp>
#include <arnsf/math/vector3.hpp>
#include <arnsf/math/vector4.hpp>

#include <benchmark/benchmark.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <vector>

namespace {

using arnsf::math::EulerAnglesd;
using arnsf::math::EulerOrder;
using arnsf::math::Matrix3d;
using arnsf::math::Matrix4d;
using arnsf::math::Quaterniond;
using arnsf::math::Transformd;
using arnsf::math::Vector2d;
using arnsf::math::Vector3d;
using arnsf::math::Vector4d;

constexpr std::size_t kInputs = 1024;  // power of two: index masking below

// Deterministic inputs without test-support code (64-bit LCG, high bits).
class InputGenerator {
public:
    double next() {
        m_state = m_state * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<double>(m_state >> 11U) * 0x1.0p-53 * 2.0 - 1.0;  // [-1, 1)
    }
    Vector2d vector2() { return {next(), next()}; }
    Vector3d vector() { return {next(), next(), next()}; }
    Vector4d vector4() { return {next(), next(), next(), next()}; }
    EulerAnglesd angles() {
        constexpr double pi = std::numbers::pi;
        return {pi * next(), pi * next(), pi * next()};
    }
    Quaterniond rotation() {
        return arnsf::math::normalize(Quaterniond::fromXYZW(next(), next(), next(), next() + 2.0));
    }

private:
    std::uint64_t m_state = 20261121U;
};

template <class T, class Make>
std::vector<T> makeInputs(Make make) {
    std::vector<T> values;
    values.reserve(kInputs);
    for (std::size_t i = 0; i < kInputs; ++i) {
        values.push_back(make());
    }
    return values;
}

// 95th percentile (nearest rank) of the repetitions, reported as an aggregate.
double percentile95(const std::vector<double>& samples) {
    if (samples.empty()) {
        return 0.0;
    }
    std::vector<double> sorted = samples;
    std::sort(sorted.begin(), sorted.end());
    const auto rank = static_cast<std::size_t>(std::ceil(0.95 * static_cast<double>(sorted.size())));
    return sorted[std::max<std::size_t>(rank, 1) - 1];
}

void BM_Vector3Dot(benchmark::State& state) {
    InputGenerator gen;
    const auto a = makeInputs<Vector3d>([&] { return gen.vector(); });
    const auto b = makeInputs<Vector3d>([&] { return gen.vector(); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(arnsf::math::dot(a[i], b[i]));
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_Vector3Normalize(benchmark::State& state) {
    InputGenerator gen;
    const auto a = makeInputs<Vector3d>([&] { return gen.vector(); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(arnsf::math::tryNormalize(a[i]));
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_Vector2Dot(benchmark::State& state) {
    InputGenerator gen;
    const auto a = makeInputs<Vector2d>([&] { return gen.vector2(); });
    const auto b = makeInputs<Vector2d>([&] { return gen.vector2(); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(arnsf::math::dot(a[i], b[i]));
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_Vector2Normalize(benchmark::State& state) {
    InputGenerator gen;
    const auto a = makeInputs<Vector2d>([&] { return gen.vector2(); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(arnsf::math::tryNormalize(a[i]));
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_Vector4Dot(benchmark::State& state) {
    InputGenerator gen;
    const auto a = makeInputs<Vector4d>([&] { return gen.vector4(); });
    const auto b = makeInputs<Vector4d>([&] { return gen.vector4(); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(arnsf::math::dot(a[i], b[i]));
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_Vector4Normalize(benchmark::State& state) {
    InputGenerator gen;
    const auto a = makeInputs<Vector4d>([&] { return gen.vector4(); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(arnsf::math::tryNormalize(a[i]));
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_QuaternionMultiply(benchmark::State& state) {
    InputGenerator gen;
    const auto a = makeInputs<Quaterniond>([&] { return gen.rotation(); });
    const auto b = makeInputs<Quaterniond>([&] { return gen.rotation(); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(a[i] * b[i]);
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_QuaternionRotate(benchmark::State& state) {
    InputGenerator gen;
    const auto q = makeInputs<Quaterniond>([&] { return gen.rotation(); });
    const auto v = makeInputs<Vector3d>([&] { return gen.vector(); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(arnsf::math::rotate(q[i], v[i]));
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_QuaternionSlerp(benchmark::State& state) {
    InputGenerator gen;
    const auto a = makeInputs<Quaterniond>([&] { return gen.rotation(); });
    const auto b = makeInputs<Quaterniond>([&] { return gen.rotation(); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(arnsf::math::slerp(a[i], b[i], 0.3));
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_Matrix3Multiply(benchmark::State& state) {
    InputGenerator gen;
    const auto a = makeInputs<Matrix3d>([&] { return arnsf::math::toRotationMatrix(gen.rotation()); });
    const auto b = makeInputs<Matrix3d>([&] { return arnsf::math::toRotationMatrix(gen.rotation()); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(a[i] * b[i]);
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_Matrix3TryInverse(benchmark::State& state) {
    InputGenerator gen;
    const auto a = makeInputs<Matrix3d>(
        [&] { return arnsf::math::toRotationMatrix(gen.rotation()) * Matrix3d::diagonal({1.0, 2.0, 0.5}); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(arnsf::math::tryInverse(a[i]));
        i = (i + 1) & (kInputs - 1);
    }
}

// Well-conditioned affine matrices (rotation, a scale of at most 4:1 and a short translation),
// so that every call runs the whole procedure and accepts.
Matrix4d affineInput(InputGenerator& gen) {
    return Matrix4d::fromAffine(arnsf::math::toRotationMatrix(gen.rotation()) * Matrix3d::diagonal({1.0, 2.0, 0.5}),
                                gen.vector());
}

void BM_Matrix4TryInverse(benchmark::State& state) {
    InputGenerator gen;
    const auto a = makeInputs<Matrix4d>([&] { return affineInput(gen); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(arnsf::math::tryInverse(a[i]));
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_Matrix4TryAffineInverse(benchmark::State& state) {
    InputGenerator gen;
    const auto a = makeInputs<Matrix4d>([&] { return affineInput(gen); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(arnsf::math::tryAffineInverse(a[i]));
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_Matrix4Multiply(benchmark::State& state) {
    InputGenerator gen;
    const auto a = makeInputs<Matrix4d>([&] { return affineInput(gen); });
    const auto b = makeInputs<Matrix4d>([&] { return affineInput(gen); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(a[i] * b[i]);
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_Matrix4MultiplyVector(benchmark::State& state) {
    InputGenerator gen;
    const auto a = makeInputs<Matrix4d>([&] { return affineInput(gen); });
    const auto v = makeInputs<Vector4d>([&] { return gen.vector4(); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(a[i] * v[i]);
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_Matrix4Determinant(benchmark::State& state) {
    InputGenerator gen;
    const auto a = makeInputs<Matrix4d>([&] { return affineInput(gen); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(arnsf::math::determinant(a[i]));
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_Matrix4TransformPoint(benchmark::State& state) {
    InputGenerator gen;
    const auto a = makeInputs<Matrix4d>([&] { return affineInput(gen); });
    const auto p = makeInputs<Vector3d>([&] { return gen.vector(); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(arnsf::math::transformPoint(a[i], p[i]));
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_Matrix4FromTransform(benchmark::State& state) {
    InputGenerator gen;
    const auto t = makeInputs<Transformd>([&] { return Transformd{gen.rotation(), gen.vector()}; });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(Matrix4d::fromTransform(t[i]));
        i = (i + 1) & (kInputs - 1);
    }
}

// The Euler benchmarks cycle through all 24 orders, so the order is a run-time value and
// cannot be folded into the measured code. Random angles rarely reach the gimbal-lock branch.
struct EulerInput {
    EulerOrder order;
    EulerAnglesd angles;
    Quaterniond rotation;  // the rotation of `angles` in `order`
};

std::vector<EulerInput> eulerInputs(InputGenerator& gen) {
    unsigned n = 0;
    return makeInputs<EulerInput>([&] {
        const auto order = static_cast<EulerOrder>(n++ % 24U);
        const EulerAnglesd angles = gen.angles();
        return EulerInput{order, angles, arnsf::math::quaternionFromEuler(order, angles)};
    });
}

void BM_QuaternionFromEuler(benchmark::State& state) {
    InputGenerator gen;
    const auto in = eulerInputs(gen);
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(arnsf::math::quaternionFromEuler(in[i].order, in[i].angles));
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_EulerFromQuaternion(benchmark::State& state) {
    InputGenerator gen;
    const auto in = eulerInputs(gen);
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(arnsf::math::eulerFromQuaternion(in[i].order, in[i].rotation));
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_TransformCompose(benchmark::State& state) {
    InputGenerator gen;
    const auto a = makeInputs<Transformd>([&] { return Transformd{gen.rotation(), gen.vector()}; });
    const auto b = makeInputs<Transformd>([&] { return Transformd{gen.rotation(), gen.vector()}; });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(a[i] * b[i]);
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_TransformApply(benchmark::State& state) {
    InputGenerator gen;
    const auto t = makeInputs<Transformd>([&] { return Transformd{gen.rotation(), gen.vector()}; });
    const auto p = makeInputs<Vector3d>([&] { return gen.vector(); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(t[i].apply(p[i]));
        i = (i + 1) & (kInputs - 1);
    }
}

}  // namespace

BENCHMARK(BM_Vector3Dot)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_Vector3Normalize)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_Vector2Dot)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_Vector2Normalize)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_Vector4Dot)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_Vector4Normalize)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_QuaternionMultiply)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_QuaternionRotate)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_QuaternionSlerp)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_Matrix3Multiply)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_Matrix3TryInverse)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_Matrix4TryInverse)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_Matrix4TryAffineInverse)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_Matrix4Multiply)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_Matrix4MultiplyVector)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_Matrix4Determinant)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_Matrix4TransformPoint)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_Matrix4FromTransform)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_QuaternionFromEuler)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_EulerFromQuaternion)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_TransformCompose)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_TransformApply)->ComputeStatistics("p95", percentile95);
