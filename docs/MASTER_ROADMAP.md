# ARNSF / ARNgine — Master Roadmap

**Document version:** 1.0\
**Status:** Planning\
**Fidelity target:** physically plausible, game-grade (ADR-037)\
**Development language:** C++23\
**Initial primary platform:** Windows\
**Build system:** CMake

---

# 1. General concept

The goal is to create an open ecosystem of our own for physical modeling, simulation and 3D visualization.

The initial idea was to create a game with extremely realistic car destruction, inspired by BeamNG.drive and The Matrix Awakens.

The concept later expanded: to create our own physics framework, a 3D engine and tools that could potentially be used in the game industry and in film.

The current fidelity target is physically plausible, stable and fast behaviour for games and visual work, not engineering-grade accuracy (ADR-037). Engineering use is a possible later direction, not a goal of the current stages.

## Core principles

1. Physically plausible behaviour, sufficient for games.

2. Efficient use of RAM, VRAM and CPU.

3. Modular architecture.

4. Scalability from low-end computers to powerful workstations.

5. Ability to extend to different types of physical simulation.

6. Open source and community-driven development.

7. Measurable performance and verifiable results.

---

# 2. ARNSF — ARN Simulation Framework

**Priority No. 1.**

A standalone C++23 framework for mathematical and physical simulation, aimed at physically plausible behaviour for games.

ARNSF must be independent of ARNgine and of other graphics engines.

## Stage 1. Foundation

- Setting up the GitHub repository.

- CMake and project structure.

- C++23.

- Basic logging system.

- Configuration.

- Error handling.

- Unit testing.

- CI/CD.

- Documentation.

**Result:** a stable foundation for the library.

## Stage 2. Math Core

- Vector2, Vector3, Vector4.

- Matrix3, Matrix4.

- Quaternion.

- Transform.

- Coordinate Systems.

- Geometric operations.

- Numerical accuracy.

- Verifying mathematical operations with tests.

**Result:** a math module of our own.

## Stage 3. Physics & Dynamics

- Position, Velocity, Acceleration.

- Newton's Laws.

- Force.

- Mass.

- Momentum.

- Impulse.

- Torque.

- Angular Velocity.

- Inertia Tensor.

- Integration Methods.

**Result:** a basic physical dynamics system.

## Stage 4. Collision System

- Bounding Volumes.

- Broad Phase.

- Narrow Phase.

- Collision Detection.

- Contact Generation.

- Collision Response.

- Spatial Partitioning.

**Result:** a system for detecting and handling collisions.

## Stage 5. Materials & Structural Physics

- Physical properties of materials.

- Elasticity.

- Plasticity.

- Stiffness.

- Damping.

- Stress and Strain.

- Structural Elements.

- Node-Beam Models.

**Result:** a foundation for modeling deformation.

## Stage 6. Deformation System

- Structural Deformation.

- Localized Deformation.

- Soft Body Foundations.

- Rigid Body Interaction.

- Damage Parameters.

- Structural Failure Models.

**Result:** the first models of physically grounded deformation.

## Stage 7. Numerical Solvers

- Numerical Integration.

- Differential Equations.

- Constraint Solvers.

- Iterative Methods.

- Stability.

- Error Analysis.

- Solver Benchmarking.

**Result:** the ability to solve more complex physical problems.

## Stage 8. Performance & Optimization

- Memory Management.

- Memory Pooling.

- Cache-Friendly Data Structures.

- Multithreading.

- SIMD.

- Profiling.

- Memory Diagnostics.

- Benchmark Suite.

- Scaling the level of detail of simulations.

**Result:** a measurable level of performance and control over resource usage.

## Stage 9. ARNSF v1.0

- API stabilization.

- Complete documentation.

- Usage examples.

- Test coverage.

- CI/CD.

- License.

- Public GitHub release.

---

# 3. ARNgine — our own 3D Simulation Engine

**Priority No. 2.**

Development of ARNgine starts once ARNSF is sufficiently stable.

The main goal is to create a 3D environment that uses ARNSF for realistic physical simulation.

## Stage 1. Engine Foundation

- Engine architecture.

- ARNSF integration.

- Resource Management.

- Scene Management.

- Entity/Component System, if needed.

- Configuration.

- Logging.

## Stage 2. Rendering Foundation

- Choice of graphics API.

- Rendering Backend.

- 3D Viewport.

- Mesh Loading.

- Materials.

- Lighting.

- Camera System.

- Basic Shaders.

## Stage 3. Physics Integration

- Integration of the ARNSF physics core.

- Rigid Body Simulation.

- Collision Integration.

- Physics Update Loop.

- Physics Debug Visualization.

- Performance Monitoring.

## Stage 4. Vehicle Simulation

- Vehicle Structure.

- Chassis.

- Suspension.

- Wheels and Tires.

- Engine and Transmission.

- Mass Distribution.

- Center of Mass.

- Vehicle Dynamics.

## Stage 5. Vehicle Destruction

- Hybrid Rigid Body + Soft Body.

- Structural Deformation.

- Body Panel Deformation.

- Component Damage.

- Functional Damage.

- Collision-Based Damage.

- Debris Simulation.

**Main demonstration goal:** a car that deforms in a physically plausible way during a collision, with the damage affecting its functionality.

## Stage 6. World & Sandbox

- Environment System.

- Terrain.

- Static and Dynamic Objects.

- Vehicle Interaction.

- Simulation Controls.

- Replay System.

- Debug Tools.

## Stage 7. ARNgine Performance

- CPU Optimization.

- GPU Optimization.

- RAM and VRAM Optimization.

- LOD.

- Culling.

- Streaming.

- Adaptive Simulation.

- Benchmarking.

## Stage 8. ARNgine v0.1.0

The first public prototype of the engine, with basic physics, 3D visualization and car simulation.

---

# 4. ARN Studio — a specialized editor

**Priority No. 3. A long-term project.**

A full editor for working with ARNgine.

To be developed after ARNgine has sufficient functionality, a stable architecture and its first users.

## Main features

- 3D Viewport.

- Scene Hierarchy.

- Object Inspector.

- Physics Inspector.

- Material Editor.

- Vehicle Editor.

- Deformation Preview.

- Simulation Controls.

- Asset Browser.

- Performance Profiler.

---

# 5. ARN Vehicle Format

A specialized `.arnvehicle` format.

The goal is to create a structured car model format for ARNgine.

Possible data:

- Geometry.

- Materials.

- Mass.

- Center of mass.

- Inertial properties.

- Body structure.

- Suspension.

- Engine.

- Transmission.

- Physical parameters of materials.

- Deformation parameters.

- Data sources.

- Reliability status of the parameters.

The format must store the provenance and the reliability of physical parameters.

---

# 6. AI Vehicle Builder

A tool for AI-assisted creation of car models.

## Main features

1. Analysis of open technical documentation.

2. Analysis of drawings and diagrams.

3. Collection of technical specifications.

4. Geometry construction.

5. Building the vehicle structure.

6. Filling in physical parameters.

7. Generating `.arnvehicle`.

8. Validation of geometry and physical data.

9. Recording of sources and reliability level.

The AI must not invent unknown engineering parameters. Unverified values must be explicitly marked.

---

# 7. MCP and AI Skills

Integration of ARNgine with Codex and Claude Code.

Capabilities:

- Creating objects.

- Importing models.

- Configuring physics.

- Creating cars.

- Running simulations.

- Checking parameters.

- Analyzing results.

- Controlling the scene through ARN Studio.

The MCP Server and AI Skills are developed after a stable editor API appears.

---

# 8. Other fields of application

ARNSF and ARNgine must not be limited to cars.

Potential directions:

- Automotive Simulation.

- Robotics.

- Mechanical Engineering.

- Structural Simulation.

- Destruction Simulation.

- Game Development.

- Film & VFX.

- Digital Twins.

Engineering use is not a goal of the current stages. If it is pursued later, verification, validation and comparison of results with real experiments will be mandatory, and no result may be presented as engineering-grade without them.

---

# 9. Implementation order

1. Completion of the current ARN Code and ARN Core projects.

2. ARNSF Foundation.

3. ARNSF Math Core.

4. ARNSF Physics & Dynamics.

5. ARNSF Collision.

6. ARNSF Materials & Deformation.

7. ARNSF Numerical Solvers.

8. ARNSF Performance & Optimization.

9. ARNSF v1.0.

10. ARNgine Foundation.

11. Rendering.

12. Physics Integration.

13. Vehicle Simulation.

14. Vehicle Destruction.

15. ARNgine v0.1.0.

16. Public development and community engagement.

17. ARN Studio.

18. ARN Vehicle Format.

19. AI Vehicle Builder.

20. MCP and AI Skills.

Stages may be refined depending on the results of research and testing.

---

# 10. Core development rules

- Do not create all subsystems at once.

- Do not sacrifice plausibility or stability for an attractive demonstration, and never present unverified accuracy as established (ADR-035).

- Do not optimize at random — measure first.

- Do not build our own implementation of everything merely for the sake of it being our own.

- Check the licenses of third-party libraries carefully.

- Keep ARNSF independent of ARNgine.

- Every significant module must have tests.

- Document architectural decisions.

- Release small verified versions instead of endless development without releases.

---

# Main goal

To create an open, modular and high-performance technology ecosystem for physical modeling, realistic destruction and 3D simulation.

**ARNSF is the foundation.\
ARNgine is the simulation engine.\
ARN Studio is the tool for working with it.**

The initial goal is realistic car destruction. The long-term goal is a universal platform for physical simulation.
