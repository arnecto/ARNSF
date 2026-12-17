// SPDX-License-Identifier: Apache-2.0
//
// Micro-benchmarks of the main geometry queries (TECHNICAL_SPECIFICATION §8.5.7: micro-benchmark
// baselines for the main queries, recorded per §9.8; no targets). `double` only, as the math
// benchmarks. Inputs are well scaled: these measure the common path, not the scaled or degenerate
// branches.

#include "benchmark_seeds.hpp"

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
#include <variant>
#include <vector>

namespace {

using arnsf::geometry::Lined;
using arnsf::geometry::Planed;
using arnsf::geometry::Rayd;
using arnsf::geometry::Segmentd;
using arnsf::geometry::Triangled;
using arnsf::math::Vector3d;

constexpr std::size_t kInputs = 1024;  // power of two: index masking below

/// A triangle of an input crossing and a point and unit direction of a line through its plane.
struct TriangleCrossing {
    Triangled triangle;
    Vector3d point;
    Vector3d direction;
};

/// Whether the line of a `TriangleCrossing` crosses the triangle or its plane outside it.
enum class Crossing : std::uint8_t { Hit, Miss };

// Deterministic inputs without test-support code (64-bit LCG, high bits), as in the math
// benchmarks. Each draw is a separate statement, so the order of the draws does not depend on the
// order in which a compiler evaluates function arguments.
class InputGenerator {
public:
    double next() {
        m_state = m_state * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<double>(m_state >> 11U) * 0x1.0p-53 * 2.0 - 1.0;  // [-1, 1)
    }
    /// A value in [low, high).
    double between(double low, double high) { return low + (high - low) * 0.5 * (next() + 1.0); }
    Vector3d vector() {
        const double x = next();
        const double y = next();
        const double z = next();
        return {x, y, z};
    }
    /// A unit vector; the components of `vector()` are never all zero in practice, and the
    /// fallback keeps the input valid if they were.
    Vector3d direction() { return arnsf::math::tryNormalize(vector()).value_or(Vector3d::unitX()); }
    Planed plane() {
        const Vector3d normal = direction();
        const double distance = next();
        return Planed::tryFromNormalDistance(normal, distance).value_or(Planed{});
    }
    Lined line() {
        const Vector3d origin = vector();
        const Vector3d unit = direction();
        return Lined::tryNormalizing(origin, unit).value_or(Lined{});
    }
    Rayd ray() {
        const Vector3d origin = vector();
        const Vector3d unit = direction();
        return Rayd::tryNormalizing(origin, unit).value_or(Rayd{});
    }
    Segmentd segment() {
        const Vector3d start = vector();
        const Vector3d end = vector();
        return {start, end};
    }
    Triangled triangle() {
        const Vector3d a = vector();
        const Vector3d b = vector();
        const Vector3d c = vector();
        return {a, b, c};
    }

    /// A triangle with `‖(b − a) × (c − a)‖ ≥ 1/4`, far from degenerate, a point in its plane and
    /// a unit direction at least about 14° from the plane (`|cos| ≥ 1/4` with the unit normal).
    /// For `Crossing::Hit` the point has barycentric weights of at least 1/30; for
    /// `Crossing::Miss` its weight of `a` is at most −1/10 (beyond the edge `bc`).
    TriangleCrossing triangleCrossing(Crossing kind) {
        Triangled t;
        Vector3d normal;
        do {
            t = triangle();
            normal = arnsf::math::cross(t.b - t.a, t.c - t.a);
        } while (arnsf::math::length(normal) < 0.25);
        normal = normal / arnsf::math::length(normal);

        double wa = between(0.1, 1.0);
        double wb = between(0.1, 1.0);
        double wc = between(0.1, 1.0);
        if (kind == Crossing::Hit) {
            const double sum = wa + wb + wc;
            wa /= sum;
            wb /= sum;
            wc /= sum;
        } else {
            wa = -wa;
            const double scale = (1.0 - wa) / (wb + wc);
            wb *= scale;
            wc *= scale;
        }
        const Vector3d point = t.a * wa + t.b * wb + t.c * wc;

        Vector3d unit;
        do {
            unit = direction();
        } while (std::abs(arnsf::math::dot(unit, normal)) < 0.25);
        return {t, point, unit};
    }

private:
    std::uint64_t m_state = arnsf_bench::kGeometryInputSeed;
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

/// Times `intersect(linear, triangle)` over inputs built so that every pair is a hit
/// (`TriangleHit`) or every pair crosses the plane outside the triangle (`NoIntersection`), so that
/// one branch is measured. Before timing, every input is checked to give that result, and the
/// fraction of hits is reported as the counter `hit_fraction`; a mismatch ends the benchmark with
/// an error, which fails the smoke test (`tools/check_benchmark_json.py`).
template <class Linear, class MakeLinear>
void runTriangleCrossings(benchmark::State& state, Crossing kind, MakeLinear makeLinear) {
    InputGenerator gen;
    std::vector<Linear> linears;
    std::vector<Triangled> triangles;
    linears.reserve(kInputs);
    triangles.reserve(kInputs);
    for (std::size_t i = 0; i < kInputs; ++i) {
        const TriangleCrossing crossing = gen.triangleCrossing(kind);
        const Linear linear = makeLinear(gen, crossing);
        triangles.push_back(crossing.triangle);
        linears.push_back(linear);
    }

    std::size_t hits = 0;
    std::size_t misses = 0;
    for (std::size_t i = 0; i < kInputs; ++i) {
        const auto result = intersect(linears[i], triangles[i]);
        hits += std::holds_alternative<arnsf::geometry::TriangleHitd>(result) ? 1U : 0U;
        misses += std::holds_alternative<arnsf::geometry::NoIntersection>(result) ? 1U : 0U;
    }
    state.counters["hit_fraction"] = static_cast<double>(hits) / static_cast<double>(kInputs);
    if ((kind == Crossing::Hit ? hits : misses) != kInputs) {
        state.SkipWithError(kind == Crossing::Hit ? "an input of the hit case is not a TriangleHit"
                                                  : "an input of the miss case is not a NoIntersection");
        return;
    }
    runPairs(state, linears, triangles, [](const Linear& l, const Triangled& t) { return intersect(l, t); });
}

/// A ray that starts between 1/2 and 2 before the crossing point and reaches it at `t` = that
/// distance.
Rayd rayThrough(InputGenerator& gen, const TriangleCrossing& crossing) {
    const double before = gen.between(0.5, 2.0);
    return Rayd::tryNormalizing(crossing.point - crossing.direction * before, crossing.direction).value_or(Rayd{});
}

/// A segment from between 1/4 and 1 before the crossing point to between 1/4 and 1 after it.
Segmentd segmentThrough(InputGenerator& gen, const TriangleCrossing& crossing) {
    const double before = gen.between(0.25, 1.0);
    const double after = gen.between(0.25, 1.0);
    return {crossing.point - crossing.direction * before, crossing.point + crossing.direction * after};
}

void BM_RayTriangleIntersectHit(benchmark::State& state) {
    runTriangleCrossings<Rayd>(state, Crossing::Hit, rayThrough);
}

void BM_RayTriangleIntersectMiss(benchmark::State& state) {
    runTriangleCrossings<Rayd>(state, Crossing::Miss, rayThrough);
}

void BM_SegmentTriangleIntersectHit(benchmark::State& state) {
    runTriangleCrossings<Segmentd>(state, Crossing::Hit, segmentThrough);
}

void BM_SegmentTriangleIntersectMiss(benchmark::State& state) {
    runTriangleCrossings<Segmentd>(state, Crossing::Miss, segmentThrough);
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
BENCHMARK(BM_RayTriangleIntersectHit)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_RayTriangleIntersectMiss)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_SegmentTriangleIntersectHit)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_SegmentTriangleIntersectMiss)->ComputeStatistics("p95", percentile95);
BENCHMARK(BM_SegmentSegmentClosestPoints)->ComputeStatistics("p95", percentile95);
