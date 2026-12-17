// SPDX-License-Identifier: Apache-2.0
//
// Micro-benchmarks of the main geometry queries (TECHNICAL_SPECIFICATION §8.5.7: micro-benchmark
// baselines for the main queries, recorded per §9.8; no targets). `double` only, as the math
// benchmarks. Inputs are well scaled: these measure the common path, not the scaled or degenerate
// branches.

#include <arnsf/geometry/closest_points.hpp>
#include <arnsf/geometry/intersection.hpp>
#include <arnsf/geometry/line.hpp>
#include <arnsf/geometry/plane.hpp>
#include <arnsf/geometry/ray.hpp>
#include <arnsf/geometry/segment.hpp>
#include <arnsf/geometry/triangle.hpp>
#include <arnsf/math/vector3.hpp>

#include <benchmark/benchmark.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace {

using arnsf::geometry::Lined;
using arnsf::geometry::Planed;
using arnsf::geometry::Rayd;
using arnsf::geometry::Segmentd;
using arnsf::geometry::Triangled;
using arnsf::math::Vector3d;

constexpr std::size_t kInputs = 1024;  // power of two: index masking below

// Deterministic inputs without test-support code (64-bit LCG, high bits), as in the math
// benchmarks.
class InputGenerator {
public:
    double next() {
        m_state = m_state * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<double>(m_state >> 11U) * 0x1.0p-53 * 2.0 - 1.0;  // [-1, 1)
    }
    Vector3d vector() { return {next(), next(), next()}; }
    /// A unit vector; the components of `vector()` are never all zero in practice, and the
    /// fallback keeps the input valid if they were.
    Vector3d direction() { return arnsf::math::tryNormalize(vector()).value_or(Vector3d::unitX()); }
    Planed plane() { return Planed::tryFromNormalDistance(direction(), next()).value_or(Planed{}); }
    Lined line() { return Lined::tryNormalizing(vector(), direction()).value_or(Lined{}); }
    Rayd ray() { return Rayd::tryNormalizing(vector(), direction()).value_or(Rayd{}); }
    Segmentd segment() { return {vector(), vector()}; }
    Triangled triangle() { return {vector(), vector(), vector()}; }

private:
    std::uint64_t m_state = 20261216U;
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

/// Runs `query(first[i], second[i])` over the inputs in turn.
template <class First, class Second, class Query>
void runPairs(benchmark::State& state, const std::vector<First>& first, const std::vector<Second>& second,
              Query query) {
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(query(first[i], second[i]));
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_PlaneSignedDistance(benchmark::State& state) {
    InputGenerator gen;
    const auto planes = makeInputs<Planed>([&] { return gen.plane(); });
    const auto points = makeInputs<Vector3d>([&] { return gen.vector(); });
    runPairs(state, planes, points, [](const Planed& p, const Vector3d& x) { return signedDistance(p, x); });
}

void BM_PlaneClosestPoint(benchmark::State& state) {
    InputGenerator gen;
    const auto planes = makeInputs<Planed>([&] { return gen.plane(); });
    const auto points = makeInputs<Vector3d>([&] { return gen.vector(); });
    runPairs(state, planes, points, [](const Planed& p, const Vector3d& x) { return closestPoint(p, x); });
}

void BM_LinePlaneIntersect(benchmark::State& state) {
    InputGenerator gen;
    const auto lines = makeInputs<Lined>([&] { return gen.line(); });
    const auto planes = makeInputs<Planed>([&] { return gen.plane(); });
    runPairs(state, lines, planes, [](const Lined& l, const Planed& p) { return intersect(l, p); });
}

void BM_RayPlaneIntersect(benchmark::State& state) {
    InputGenerator gen;
    const auto rays = makeInputs<Rayd>([&] { return gen.ray(); });
    const auto planes = makeInputs<Planed>([&] { return gen.plane(); });
    runPairs(state, rays, planes, [](const Rayd& r, const Planed& p) { return intersect(r, p); });
}

void BM_SegmentPlaneIntersect(benchmark::State& state) {
    InputGenerator gen;
    const auto segments = makeInputs<Segmentd>([&] { return gen.segment(); });
    const auto planes = makeInputs<Planed>([&] { return gen.plane(); });
    runPairs(state, segments, planes, [](const Segmentd& s, const Planed& p) { return intersect(s, p); });
}

void BM_PlanePlaneIntersect(benchmark::State& state) {
    InputGenerator gen;
    const auto first = makeInputs<Planed>([&] { return gen.plane(); });
    const auto second = makeInputs<Planed>([&] { return gen.plane(); });
    runPairs(state, first, second, [](const Planed& a, const Planed& b) { return intersect(a, b); });
}

void BM_TriangleTryNormal(benchmark::State& state) {
    InputGenerator gen;
    const auto triangles = makeInputs<Triangled>([&] { return gen.triangle(); });
    std::size_t i = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(tryNormal(triangles[i]));
        i = (i + 1) & (kInputs - 1);
    }
}

void BM_TriangleTryBarycentric(benchmark::State& state) {
    InputGenerator gen;
    const auto triangles = makeInputs<Triangled>([&] { return gen.triangle(); });
    const auto points = makeInputs<Vector3d>([&] { return gen.vector(); });
    runPairs(state, triangles, points, [](const Triangled& t, const Vector3d& x) { return tryBarycentric(t, x); });
}

void BM_TriangleClosestPoint(benchmark::State& state) {
    InputGenerator gen;
    const auto triangles = makeInputs<Triangled>([&] { return gen.triangle(); });
    const auto points = makeInputs<Vector3d>([&] { return gen.vector(); });
    runPairs(state, triangles, points, [](const Triangled& t, const Vector3d& x) { return closestPoint(t, x); });
}

void BM_RayTriangleIntersect(benchmark::State& state) {
    InputGenerator gen;
    const auto rays = makeInputs<Rayd>([&] { return gen.ray(); });
    const auto triangles = makeInputs<Triangled>([&] { return gen.triangle(); });
    runPairs(state, rays, triangles, [](const Rayd& r, const Triangled& t) { return intersect(r, t); });
}

void BM_SegmentTriangleIntersect(benchmark::State& state) {
    InputGenerator gen;
    const auto segments = makeInputs<Segmentd>([&] { return gen.segment(); });
    const auto triangles = makeInputs<Triangled>([&] { return gen.triangle(); });
    runPairs(state, segments, triangles, [](const Segmentd& s, const Triangled& t) { return intersect(s, t); });
}

void BM_SegmentSegmentClosestPoints(benchmark::State& state) {
    InputGenerator gen;
    const auto first = makeInputs<Segmentd>([&] { return gen.segment(); });
    const auto second = makeInputs<Segmentd>([&] { return gen.segment(); });
    runPairs(state, first, second, [](const Segmentd& a, const Segmentd& b) { return closestPoints(a, b); });
}

}  // namespace

BENCHMARK(BM_PlaneSignedDistance)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_PlaneClosestPoint)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_LinePlaneIntersect)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_RayPlaneIntersect)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_SegmentPlaneIntersect)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_PlanePlaneIntersect)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_TriangleTryNormal)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_TriangleTryBarycentric)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_TriangleClosestPoint)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_RayTriangleIntersect)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_SegmentTriangleIntersect)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_SegmentSegmentClosestPoints)->ComputeStatistics("p95", percentile95);
