# SPDX-License-Identifier: Apache-2.0
#
# arnsf::geometry — static library (ARCHITECTURE §2; TECHNICAL_SPECIFICATION §8.5.2; ADR-030).
# The primitive types and their non-G-7 procedures (factories, transformed, point queries) are
# defined in the public headers. The compiled sources hold the G-7 procedures implemented so far
# (scaling, triangle degeneracy, normal and point queries, Plane factories and point queries,
# plane and triangle intersections, segment pairs) and the floating-point model guard query.

arnsf_add_module(geometry
    SOURCES
        src/closest_points.cpp
        src/fp_model.cpp
        src/intersect_plane.cpp
        src/intersect_triangle.cpp
        src/plane.cpp
        src/triangle.cpp
    DEPENDS math core)

# No interprocedural or link-time optimization for geometry (§8.5.2, ADR-030), also when a
# consumer enables it through CMake's generic IPO variable or those of the four standard
# configurations. Not overridden: IPO variables of custom configurations and raw flags such as
# -flto or /GL given by a consumer.
set_target_properties(arnsf_geometry PROPERTIES
    INTERPROCEDURAL_OPTIMIZATION OFF
    INTERPROCEDURAL_OPTIMIZATION_DEBUG OFF
    INTERPROCEDURAL_OPTIMIZATION_RELEASE OFF
    INTERPROCEDURAL_OPTIMIZATION_RELWITHDEBINFO OFF
    INTERPROCEDURAL_OPTIMIZATION_MINSIZEREL OFF)

# Known consequence: a GCC or Clang consumer that compiles everything with -ffast-math or
# -ffinite-math-only cannot build this target (fp_model.hpp rejects it), even if it uses no
# geometry. With MSVC, ARNSF's own /fp:precise takes precedence for this target.
