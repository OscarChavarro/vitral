# Strategy: Vitral as the source of other programs

Vitral is not meant to be linked whole. It is the DNA: organized knowledge of
computer graphics, from which specific programs are made. povCpp and rpkCpp are
the first of them, and they build against a checkout of Vitral. The tool that
would extract a minimal program does not exist yet. This document says what the
strategy is and what it still lacks.

## The parts

| Name | Project | Role |
|---|---|---|
| DNA | Vitral | Models, contracts and one clear implementation of each algorithm, with its reference |
| Protein | rpkCpp | RenderPark: radiosity, stochastic raytracing, bidirectional path tracing, photon maps |
| Protein | povCpp | POV-Ray 1.0, with its scene language and identical images |
| Ribosome | dependencyGraphAnalyzer | Today, a browser of dependencies and groups; later, the extractor |

A protein keeps what is its own (language of the scenes, options, materials,
historical tolerances). What two programs need goes to Vitral: see
[renderingConvergenceRoadmap.md](renderingConvergenceRoadmap.md).

## Principles

- **The core does not depend on technology.** Models, algorithms and interaction
  are in `base`; OpenGL, Vulkan, WebGL and the window systems are adapters.
- **Four ports, one architecture.** The same classes and methods in Java, C++,
  Turbo C++ and TypeScript. Java is the reference for the names. Rust will be
  the last port ([rustPreparationPlan.md](rustPreparationPlan.md)).
- **The hard part is verification, not writing.** Golden images, differential
  tests and references to papers are what lets an agent change every port
  without inventing behaviour.
- **Appearance, light and integration are separate**: the material says how a
  surface responds, the provider what light arrives, and the integrator how
  they combine ([commonMaterialPlan.md](commonMaterialPlan.md)).
- **Materials converge by what they answer, not by becoming one class.**
  `PovRayMaterial` keeps its layers and its arithmetic.
- **Old looks stay reproducible.** A new model never changes an old image; it is
  another choice.

## State of the scope

| Area | State |
|---|---|
| Classical visibility, Whitted raytracing, CSG | Four ports |
| Radiosity (hierarchical Galerkin, discontinuity meshing) | Four ports, as a library; the program is rpkCpp |
| Stochastic raytracing, bidirectional path tracing, photon maps | In rpkCpp, not in Vitral |
| Vulkan 1.4 | C++ ([vulkanPlan.md](vulkanPlan.md)) |
| Signed distances and raymarching | C++ ([sdfPlan.md](sdfPlan.md)) |
| Volume rendering with participating media, splats | None |
| Rust | None |

## Limits

- There is no continuous integration: the suites run on request, so the parity
  of the ports is only as recent as the last run.
- A protein needs a checkout of Vitral to be built.

## Future work

1. **The ribosome.** From a request ("a raytracer, in Java"):
   - a plan of capabilities: renderer, formats, backend, platform. An agent may
     write it, but the extraction after it is deterministic;
   - the closure of dependencies, with those that the sources do not show:
     shaders, resources, native libraries, build files;
   - the sources, the build, a skeleton of the program, its tests, and a
     manifest with the revision of Vitral and the hash of each file, to repeat
     the extraction later and tell the local changes apart;
   - the check: it compiles, it passes its tests and its images, and removing
     any file breaks something.

   The unit is the file: cutting methods would make the result stop looking
   like Vitral. First case: povCpp without a checkout of Vitral, with its 108
   scenes identical.
2. **Continuous integration** of the four ports with their golden images.
3. **The stochastic integrators in Vitral**, then volume rendering and splats.
   Each family keeps its own scene model; they share camera, sampling,
   acceleration, image and tone mapping.
