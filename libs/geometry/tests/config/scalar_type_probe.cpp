// SPDX-License-Identifier: Apache-2.0
//
// Configure-time probe for the scalar-type rule of the geometry primitives
// (TECHNICAL_SPECIFICATION §8.5.2, ADR-031). It is compiled, never linked or run: with `double`
// as a control, and with ARNSF_PROBE_UNSUPPORTED_SCALAR, under which the primitive named by
// ARNSF_PROBE_PRIMITIVE must fail to compile with the module's own diagnostic.

#include <arnsf/geometry/box.hpp>
#include <arnsf/geometry/capsule.hpp>
#include <arnsf/geometry/closest_points.hpp>
#include <arnsf/geometry/intersection.hpp>
#include <arnsf/geometry/line.hpp>
#include <arnsf/geometry/plane.hpp>
#include <arnsf/geometry/point_on_line.hpp>
#include <arnsf/geometry/ray.hpp>
#include <arnsf/geometry/segment.hpp>
#include <arnsf/geometry/sphere.hpp>
#include <arnsf/geometry/triangle.hpp>

#include <cstddef>

#ifdef ARNSF_PROBE_UNSUPPORTED_SCALAR
using ProbeScalar = long double;
#else
using ProbeScalar = double;
#endif

std::size_t arnsfGeometryScalarTypeProbe() {
    return sizeof(arnsf::geometry::ARNSF_PROBE_PRIMITIVE<ProbeScalar>);
}
