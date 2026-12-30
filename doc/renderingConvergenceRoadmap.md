# Rendering convergence roadmap: VITRAL, povCpp, rpkCpp and simpleRaytracer

Status: recommendations, for discussion.

This document gathers what the four C++ rendering programs share, and
recommends how to move more of them into VITRAL without making VITRAL's base
harder to read. It covers six themes:

- acceleration structures;
- ray query backends (CPU, Vulkan and Intel Embree);
- a family of raytracers;
- Galerkin radiosity as a diffuse global illumination input to a raytracer;
- the MGF reader;
- the Vulkan 1.4 path.

The existing plans stay authoritative for their own scope, and this document
points to them instead of repeating them.

Trees reviewed (2026-12-07, second pass in the evening):

| Short name | Location | Revision |
| --- | --- | --- |
| VITRAL | `~/VITRAL/vitral` (`cpp/` mainly) | `77726d6ac` (cubature rules and low-discrepancy sequences, all four ports) |
| RPK | `/paradigmas/master/algoritmos_basicos_3d/renderpark/rpkCpp` | `6d91b07c` (numerical analysis moved to VITRAL, all four ports), with an uncommitted working tree: the removal of RPK's material layer, in progress (§1.4) |
| POV | `/paradigmas/master/algoritmos_basicos_3d/povray_1.0_1992/povCpp` | `a1fb6f03`; its VITRAL mirror is at `fc4db6087` (`base/VITRAL_SOURCE`) and lacks only the two new `numericalAnalysis` packages |
| VK | `/paradigmas/master/vulkan/simpleRaytracer` | `0586e7b`; `scripts/syncVitral.sh --check` reports its pruned copy in sync with both `fc4db6087` and `77726d6ac`, but no pin is recorded (§11) |
| DGA | `/paradigmas/master/VSDK/dependencyGraphAnalyzer` | `f2de7df`, catalog projects `vitralCpp`, `povCpp1`, `renderpark`, `vulkanSimple`; the `renderpark*` catalogs have uncommitted regrouping after the move and were not queried again |

Plans this one builds on:

- VITRAL:
  - `doc/bvhPlan.md`, including its redesign note;
  - `doc/flatBinaryTreeContract.md`;
  - `doc/materialToVitralPlan.md`;
  - `doc/raytracingMigrationsPlan.md`;
  - `doc/portParityPlan.md`;
  - `doc/thinAdaptersPlan.md`.
- RPK:
  - `doc/vitralAlignmentPlan.md`;
  - `doc/vitralNormalizationAnalysis.md`;
  - `doc/rpkMgfSeparationPlan.md`;
  - `doc/mgfPlan.md` (the MGF reader before its move, §8);
  - `doc/gpuPlan.md` and its three alternatives.
- POV:
  - `doc/vitralPlan.md`;
  - `doc/vitralImplementation.md`;
  - `doc/bvhPlan.md`;
  - `doc/designObjectives.md`.
- VK:
  - `doc/vitralConvergencePlan.md`;
  - `doc/vulkanReuseAnalysis.md`;
  - `doc/materialModelRecommendations.md`;
  - `vulkan14/README.md`.

## 1. Where the four programs stand

### 1.1 What each one owns and what it takes from VITRAL

| | VITRAL (cpp) | POV | RPK | VK |
| --- | --- | --- | --- | --- |
| Purpose | Toolkit and testbed of algorithms from the literature | POV-Ray 1.0 rewrite, byte-identical to the 1992 renderer on 108 scenes | RenderPark: Galerkin and stochastic radiosity, Monte Carlo raytracers, 4 ports | Whitted raytracer on Vulkan 1.4, two GPU backends (`rtx`, `gpu-compute`) |
| How it takes VITRAL | It is VITRAL | Links `vitral_base` of the checkout; `base/src/main` is an audited mirror of the whole VITRAL base | Byte-identical subset per port (`scripts/vitralSubset.sh`) | Pruned unmodified copy (`scripts/syncVitral.sh`, `VITRAL_UPSTREAM`) |
| Geometry | All `Geometry` classes, CSG, B-rep solids | None of its own: parses straight into VITRAL geometries (audited) | `Patch` over VITRAL `PlanarFace`; `RpkGeometry`, `MeshSurface`, `Compound`, `PatchSet` for clusters | `TriangleMesh` from `ReaderObj`; `Sphere` and `InfinitePlane` mirrored in GLSL |
| Scene | `SimpleScene`, `SimpleBody`, `SceneSolid`, snapshots | `Scene : SimpleScene`, `PovrayBody : SceneSolid`, POV CSG on VITRAL `CsgTree` | Its own `Scene`: flat patch list, cluster hierarchy, dense face tables; the C++ port holds a VITRAL `Camera` | App model records built from VITRAL classes |
| Camera rays | `CameraRaySampler`, built from a `Camera` or a `CameraSnapshot` | VITRAL camera records | `CameraRaySampler` in the C++ port; the Java, TypeScript and Turbo C++ ports keep their own camera | Look-at and perspective matrices in `GlobalUniformsBuilder` |
| Ray acceleration | `spatialIndex` (BVH, grid, linear), mesh-level BVH, instance BVH; the scene level is still a linear loop over bodies | `AabbBinHierarchy` for wide CSG unions; its own `ProjectedTriangleTraversal` for meshes; a linear scan over world boxes at the top | `SceneQuery` over `BinnedSahSpatialIndex`, `GridSpatialIndex` or `LinearSpatialIndex` on its face table | `BinnedSahHierarchy` and `BinnedSahInstanceHierarchy` flattened to GPU buffers (`gpu-compute`), hardware BLAS / TLAS (`rtx`) |
| Materials and shading | `SimpleMaterial` (heuristic Whitted), `PhongMaterial` / `PhongLobe` (radiometric, from RPK), CPU and GLSL shaders | POV materials, pigments, normals and shaders (its own) | `RpkMaterial` as forwarding views over VITRAL `PhongMaterial`, being removed (§1.4) | GLSL copy of the Whitted model (`wavefrontShading.glsl`) |
| Numerical analysis | Polynomial solvers, look-up tables, cubature rules, low-discrepancy sequences | VITRAL polynomial solvers | VITRAL cubature rules and low-discrepancy sequences (since `093429e9`); its own `drand48` use | None |
| Display options | `RendererConfiguration` | Its own render settings in `Scene` | `RpkConfiguration`, which holds a VITRAL `RendererConfiguration` (C++ port); the engine receives only the values it consumes | Command line options of the example |
| Renderers | `SimpleRaytracer`, `ParallelRaytracer`, OpenGL 4 / 1, hidden line (serial and parallel Appel) and hidden surface renderers | `RenderEngine`, POV shaders and the bake (`bakedScene`) | `RadianceMethod` (Galerkin, stochastic Jacobi, random walk, photon map) and `RayTracer` (ray caster, ray matter, stochastic, bidirectional) | `VulkanRaytracingRenderer`, `VulkanComputeRaytracingRenderer`, parametric wavefront tracer |
| Parallelism | `ParallelRaytracer` (tiles, `java::util::concurrent`), `ParallelHiddenLineRenderer` | Tiles with N threads in `RenderEngine` | Parallel Jacobi with serial-order commit; parallel final trace after Random Walk | GPU |
| Input formats | OBJ, PLY, MIT `.ray`, 3DS, MD2, STL, STEP, altimetry (GTS and VTK writers) | `.pov` | `.mgf` | OBJ / MTL |

### 1.2 What the dependency models say

The DGA backend was queried with `analyze_grouping` at the morning revisions
(VITRAL `fc4db6087`, RPK `da4d8195`). A node is a source file (`.h` and
`.cpp` count separately). Its group folders are `etc/vitralCpp`,
`etc/povray1`, `etc/renderpark` and `etc/vulkanSimple`. The RPK row predates
the numerical analysis move; the file counts below it are current.

| Project | Nodes | Relations | Backward (red) relations | Notes |
| --- | --- | --- | --- | --- |
| `vitralCpp` (base + opengl4) | 1571 | 6101 | 0 | 174 orphans: files of the last VITRAL changes not yet in a group (`CameraRaySampler`, the MD2 viewer, `gui/controllers`, `gui/visualAnalytics`, `fixtures`, `DialogFormLayout`, the widget variables, ...); `64_gui_gizmo` and `64_gui_viewport` depend on each other (7 relations each way) |
| `povCpp1` | 1764 | 6453 | 0 | 1075 nodes in `11_vsdk` (VITRAL) and 162 in `10_java`; 171 orphans, the same new VITRAL files; about 310 POV nodes of its own |
| `renderpark` | 963 | 3378 | 0 | 0 orphans; 314 nodes in `12_vitral` and 95 in `11_java`; about 520 RPK nodes of its own, of which 80 are Galerkin, 69 are the MGF reader (`34_io_mgf` 22, `32_io_context` 42, `30_io_mgf_builder` 3, `33_io_mgf_rpk` 2; on 2026-12-09, after `doc/mgfPlan.md`, 78 in `34_io_mgf` and 2 in `35_io_mgf_rpk`) and 177 are the raytracer family (groups 61 to 65) |
| `vulkanSimple` (base subset + `glfw` + `vulkan14` + `WhittedRaytracer`) | 685 | 2659 | 0 | 354 grouped VITRAL `vsdk` nodes and 89 `java` nodes; 27 orphans, VITRAL files that entered the subset with the pin `fc4db6087` (`java/util/concurrent`, `ParallelHiddenLineRenderer`, `FilePersistenceElement`, ...); 4 `glfw` nodes, 117 nodes of the `vulkan14` library (groups 70 to 84) and 64 application nodes (groups 90 to 99); `78_vulkan_image` and `78_vulkan_memory` depend on each other |

The layering of the four projects is clean, so the remaining work is about
*where* code lives, not about cycles. The VITRAL groups give the layers every
application should keep:

- common `11`–`17`;
- media `19`;
- material `21`;
- geometry `22`;
- scene, camera and light `23`–`25`;
- io `31`–`37`;
- render `71`;
- OpenGL `72`.

POV, RPK and VK put their own groups above them, in the same order. In VK:

- the VITRAL nodes use the group of the same file in `etc/vitralCpp`;
- the `vulkan14` packages are layered by their real dependencies:
  - `common`, `debug` and `context` at the bottom;
  - then `command`; `samplers`, `dynamicRendering`, `descriptorSets` and
    `shader`;
  - then the low-level allocator; `resource` and `buffer`; `memoryCopy`;
    `memory` and `image`;
  - then `pipeline` and `swapChain`;
  - on top, `bottomLevelAccelerationStructure`, `rayTracing`,
    `topLevelAccelerationStructure` and `computeRayTracing`.

  This confirms what `vulkanReuseAnalysis.md` says: the ray tracing packages
  sit on top of the core, and nothing in the core uses them.

The one cycle left in the library is between `memory` and `image`:

- `VulkanResourceAllocator.cpp` and `VulkanResourceAllocatorDma.cpp` use
  `VulkanImages.h`;
- `VulkanOffscreenRenderTarget.cpp` uses `VulkanResourceAllocator.h`.

Moving the image create-info helpers below the allocator, or the offscreen
target above it, would break the cycle before the move to VITRAL.

The application is layered as follows, from the bottom:

- `model`;
- `render/common`;
- `animation`;
- `render/scene`;
- `io/SceneLoader`;
- `render/orchestration`;
- `gui` (`WindowInteraction` drives `VulkanRenderer`);
- `Main`.

`testsuite/vulkan14/CrtSimulator` is not in the catalog entry. Its `Main`,
`CommandOptionsProcessor` and `gui/WindowInteraction` have the same relative
paths as the raytracer's and would merge into the same nodes; it needs its
own catalog entry.

In RPK, the display options (`options/RpkConfiguration`, group `50_options`)
are used only by the OpenGL viewer (`52_render_opengl`) and the application
(`71`, `72`). None of the engine groups (scene, Galerkin, raycasting, io)
depends on them.

Files of the VITRAL subset shared by the three applications (from their
on-disk mirrors, every file of `base/src/main`):

| Mirror | Files |
| --- | --- |
| POV `base/src/main` | 1403 (the whole VITRAL base at `fc4db6087`; the next sync adds the 25 files of the two new `numericalAnalysis` packages) |
| VK `base/src/main` | 470 |
| RPK `cpp/base/src/main` | 430 (`vitralSubset.sh --check` passes against `77726d6ac`) |
| In all three | 306 |

The 306 files are:

- 83 `java` files;
- 108 geometry files: `22_geometry_volume` 55, `22_geometry_element` 35,
  `22_geometry_surface` 16, `22_geometry` 2;
- 27 acceleration structure files (`22_geometry_bounding_volume_hierarchy`
  and `GridSpatialIndex.txx`);
- 23 media files;
- 13 linear algebra files;
- 10 common files;
- the remaining 42 in small groups: statistics (`RaytraceStatistics`,
  `RaytraceCounters`), persistence labels and elements, material, image io,
  data structures, memory management, camera (`Camera`, `CameraSnapshot`),
  processing, color, logging, numerics and io wrappers.

VK's subset is contained in POV's, and RPK's will be again after POV's next
sync. VK and RPK share 306 files:
RPK adds `CameraRaySampler`, `PhongMaterial`, `RendererConfiguration`,
`RenderRayStatistics` and the 25 files of `mathCore/numericalAnalysis/cubatureRules`
and `mathCore/numericalAnalysis/lowDiscrepancySequences`, among others; VK adds the scene package with the
polyhedral solid operators (B-rep booleans) that `SimpleScene` pulls, the
geometry readers and GUI classes. Geometry and acceleration structures are the
thickest common layer, and the right place to invest first (§4).

A cheap way to measure progress on this roadmap is the number of nodes of
each application outside its VITRAL and `java` groups: about 310 for POV,
and 64 for VK (plus the 117 of the `vulkan14` library, which are meant to
move to VITRAL as a whole). For RPK, counted as the `.h`, `.cpp` and `.txx`
files of `cpp/rpkBase/src/main`, `cpp/rpkOpenGL1` and the application, the
number went from 522 at `da4d8195` to 501 at `6d91b07c`:

- 21 numerical analysis files left for VITRAL (cubature rules, the quasi
  Monte Carlo sequences and their headers);
- RPK's own `render/RendererConfiguration` became `options/RpkConfiguration`,
  which holds VITRAL's `RendererConfiguration` (no change in the count);
- `PatchVisitor` moved from `numericalAnalysis` to RPK's `elements` (no
  change either).

Its 426 engine files are now 177 raytracer family (`raycasting`), 80
Galerkin, 75 io (of which 69 were the MGF reader; 78 after the 2026-12-09 cleanup, §8), 29 scene, 21 elements, 14
render, 12 skin, 9 material, 7 command line options and 2 options. Every
move into VITRAL should shrink that number in at least one program. If it
does not, it is not a convergence step.

### 1.3 Already common

These parts are single-sourced in VITRAL and used by more than one program:

- the `java::` layer;
- double precision linear algebra;
- `Ray`;
- the `Geometry` contract;
- `SceneSolid` / `SimpleBody`;
- the CSG tree and both evaluators;
- `spatialIndex` and `boundingVolumeHierarchy`, with the flat binary tree
  contract;
- `PhongMaterial` / `PhongLobe` / `ScatteringFrame`;
- tone mapping;
- `RenderRayStatistics`;
- `ImagePersistence`;
- `Camera`, `CameraSnapshot` and `CameraRaySampler`;
- `RendererConfiguration` for the display options both RPK and VITRAL have;
- the solid texture noise;
- the polynomial solvers;
- the cubature rules (`mathCore/numericalAnalysis/cubatureRules`: `CubatureRule`,
  `TriangleCubatureRule`, `QuadrilateralCubatureRule`, `BoxCubatureRule`),
  which Galerkin (form factors, element projections) and the basis of
  stochastic radiosity use;
- the low-discrepancy sequences
  (`mathCore/numericalAnalysis/lowDiscrepancySequences`: `Halton`, `ScrambledHalton`,
  `Sobol`, `Faure`, `Niederreiter31`, `Niederreiter63`), which stochastic
  Jacobi and the samplers of the Monte Carlo raytracers (`Sample4d`,
  `SamplerConfig`) use.

The last two joined VITRAL on 2026-12-07 in all four ports at once, with
their unit tests and characterization hashes (`portParityPlan.md`, update of
that date), and the four RPK ports now take them from their VITRAL subset.
Turbo C++ has no `Niederreiter63` (no 64-bit integer type). This is the first
move of an RPK algorithm package into VITRAL, and its recipe is the one to
repeat (§10.1):

1. reshape the package inside RPK (`4ddc8846`) until it depends only on the
   `java::` layer and VITRAL;
2. add it to VITRAL in the four ports in one change, with unit tests;
3. delete it from each RPK port, refresh the subset, and check the corpus.

This is a solid base. The next steps are on top of it, not under it.

### 1.4 Work in progress outside this document

An agent in RPK is removing RPK's material layer so that RPK depends directly
on VITRAL's `PhongMaterial` and `PhongLobe`. Its uncommitted first slice
(C++, Java and Turbo C++) removes the dead texture path: the `Texture` of
`RpkMaterial`, the texture coordinates of `RpkVertex` and `MeshSurface`, and
`Patch::textureCoordAtUv`. The remaining files of RPK's `material` package
are `RpkMaterial`, the BSDF and EDF views
(`PhongBidirectionalScatteringDistributionFunction`,
`PhongEmittanceDistributionFunction`), `BsdfComponentInfo` and
`RefractionIndex`.

This reverses the order of `materialToVitralPlan.md` §8, which split
VITRAL's `PhongMaterial` first (stage 3) and let RPK adopt the split after
(stage 4). Two consequences:

- Do not change VITRAL's `environment/material` while that work is open. A
  change there forces a subset refresh in the middle of it.
- When it ends, revise stages 2, 3 and 5 of the material plan against the
  result (decision D8).

## 2. Principles that keep the base simple

1. **Base is models, contracts and reference algorithms.** `vitral_base`
   keeps:
   - the data models (geometry, scene, material, camera, light);
   - the query contracts (ray query, radiance query);
   - one clear reference implementation of each algorithm, with its
     literature reference.

   Heavy algorithms with many classes (Galerkin, bidirectional path tracing,
   photon maps) and every third-party dependency (Vulkan, Embree) go to
   optional sibling modules of `cpp/`, as `opengl4/` already is.
2. **No external dependency in `base/`.** Base stays C++11, `java::` layer,
   no STL, no GPU headers, no Embree headers, usable by the minimal kernel
   and portable to Java, TypeScript and Turbo C++. A module that needs a
   library is added by `cpp/CMakeLists.txt` only when `find_package`
   succeeds (as `gtk4`).
3. **Thin adapters.** `thinAdaptersPlan.md` already governs the OpenGL,
   window system and WebGL adapters: a method stays in an adapter only if
   it uses that adapter's technology, and everything else (what to draw,
   geometry built for presentation, plain algorithms) lives in `base`. The
   Vulkan and Embree modules follow the same rule. They translate prepared
   scenes and batches to the library, and decide nothing about shading,
   sampling or scene content.
4. **Rule of two.** Introduce an abstraction only when two real
   implementations exist in the same change. A ray query backend interface
   comes with the CPU backend and a second one. An integrator interface
   comes with ray casting and Whitted. The Vulkan library learned this the
   hard way: its core was biased toward ray tracing until a second program
   (`CrtSimulator`) used it (`vulkanReuseAnalysis.md`).
5. **One implementation per mathematical object, several algorithms per
   operation.** This is POV's founding rule (`vitralPlan.md` §1), and it
   applies to everything here:
   - no "GPU sphere" class next to `Sphere`;
   - a GLSL file is a mirror of one VITRAL class, with the same name, the
     same local coordinates and the same algorithm;
   - strategies (BVH or grid, heuristic or Roth CSG, CPU or GPU backend) are
     selectable objects, not copies of the geometry.
6. **Families, not chains.** Express related algorithms as siblings behind
   one small interface, composed with strategy objects. Do not make a path
   tracer a subclass of a Whitted raytracer that is a subclass of a ray
   caster: they share the camera, the pixel loop and the ray queries, not
   their light transport.
7. **Data contracts at the CPU / GPU / library boundaries.** Exchange flat
   arrays of records with a written contract, as
   `flatBinaryTreeContract.md` does, instead of callbacks per ray. Flat
   batches are what a GPU, Embree's packet calls and a worker pool all want.
   A per-ray virtual call stays acceptable inside one CPU backend.
8. **No virtual calls on the hot records.** These two measured lessons
   decide the design of traversal code:
   - POV measured 139 s against 123 s when the box type got a vptr;
   - VITRAL's grid needed `queryWith<Test>` to inline the primitive test.

   Polymorphism belongs to build time and to coarse-grained calls.
9. **Algorithms take values, not display settings.** An algorithm receives
   the values it consumes from its caller. It never receives the
   configuration object of a viewer. RPK's engine follows this rule: its
   radiance methods get `smoothShading` and `backfaceCulling` as
   parameters. Their callers read these values from the display options.
10. **Moves are verified like refactors.** Use the existing gates:
    - POV: byte-identical images;
    - RPK: AE = 0 against its goldens, and T4 timing;
    - VITRAL: `cmp` on the MIT scenes;
    - VK: reference image pixel identical.

    Do not combine a move with a behavior fix (`materialToVitralPlan.md` §8).
    A GPU or Embree path gets a bounded-difference gate of its own, never in
    place of the CPU reference.
11. **Ports.** Base contracts and reference algorithms follow the port parity
    rules (`portParityPlan.md`, `raytracingMigrationsPlan.md`): cpp first,
    then Java, TypeScript and Turbo C++. The Vulkan and Embree modules, and
    at first the global illumination module, are C++ only. Each new base
    contract must have a design that the other ports can follow; Turbo C++
    may stay serial.

## 3. Target layout

```
cpp/base/                         vitral_base: models, contracts, reference algorithms
  environment/camera/CameraRaySampler          camera rays (exists, §6)
  environment/geometry/accelerationStructure   (today boundingVolumeHierarchy + spatialIndex, §4)
  environment/material/...                     RadiometricMaterial and models (materialToVitralPlan)
  io/geometry/mgf                              MGF reader: MgfReader, its model and builder contract, _Mgf* helpers (§8)
  mathCore/numericalAnalysis/cubatureRules              cubature rules (from RPK, exists)
  mathCore/numericalAnalysis/lowDiscrepancySequences    quasi Monte Carlo sequences (from RPK, exists)
  mathCore/numericalAnalysis/monteCarlo                 drand48 and SplitMix64 sources, stratified sampling (from RPK, §6)
  render/rayQuery                              RayQueryBackend contract, ray / hit batch records,
                                               CPU backend over accelerationStructure (§5)
  render/raytracing                            Raytracer family core: driver, sampler, filter,
                                               ray casting and Whitted integrators (§6)
  render/radiance                              RadianceSolution contract (§7)
cpp/globalIllumination/           vitral_globalIllumination, optional, C++ only at first
  radiosity/galerkin                           Galerkin solver extracted from RPK (§7)
  monteCarlo/pathTracing, bidirectional, photonMap   integrators moved from RPK (§6)
cpp/vulkan14/                     vitral_vulkan14 core (from VK's vulkan14/), needs the Vulkan SDK
cpp/vulkan14RayTracing/           BLAS / TLAS / pipelines / compute traversal, Vulkan RayQueryBackend
cpp/embree4/                      vitral_embree4: Embree RayQueryBackend, needs Embree 4
cpp/testsuite/Vulkan14Examples/RaytracingVulkanExample   (VK's WhittedRaytracer)
etc/vulkanShaders/                generic GLSL: traversal, one file per VITRAL geometry class,
                                  Whitted shading, display encoding, fullscreen pass
```

Package and module names are proposals. What matters is the dependency
direction:

```
base  <-  globalIllumination
base  <-  vulkan14  <-  vulkan14RayTracing
base  <-  embree4
```

Applications depend on whichever modules they use, and nothing points back.

What stays in each application:

| Program | Keeps |
| --- | --- |
| POV | The `.pov` parser; POV materials, pigments, normals, layers and shaders; the bake (`bakedScene`) and its render policies (antialiasing, `bounded_by` / `clipped_by`, historical tolerances); POV-specific Vulkan shaders (pigments, normals, POV shading) in its own `etc/` |
| RPK | The CLI and options; its display options (`RpkConfiguration`), the OpenGL 1 viewer and debug tools; the four ports; its corpus and goldens; adapters between its scene tables and VITRAL until §7 is done |
| VK | After the move: nothing but a thin example, or it becomes the VITRAL example itself; `CrtSimulator` stays an application (its phosphor model is simulation, not Vulkan) |

## 4. Acceleration structures

There are three shapes of the same idea:

- VITRAL: `SpatialIndex` for primitives by box, and
  `TriangleAccelerationStructure` for meshes;
- POV: `AabbBinHierarchy` and `ProjectedTriangleTraversal`;
- RPK: `SceneQuery` over a `SpatialIndex`.

The VK GPU path consumes the flat tree.

Do:

1. **Settle the redesign questions of `bvhPlan.md` before more users
   arrive.**
   - Keep one generic service (`SpatialIndex`) and make the mesh level an
     adapter over it with a triangle test, as `GridTriangleHierarchy`
     already is.
   - Rename the package once (for example `accelerationStructure`), before
     the Java, TypeScript and Turbo C++ ports copy the layout.
   - Name the two levels explicitly, as Vulkan and Embree do:
     - a bottom level over the primitives of one shape;
     - a top level over transformed instances
       (`BinnedSahInstanceHierarchy`).
2. **One query contract for both levels and every backend**:
   - closest hit, with the brute-force tie rule;
   - any hit, with an optional **candidate filter** and a
     caller-owned workspace;
   - per-level counters.

   The filter is what RPK needs: its shadow rays exclude the receiver, the
   source, their twins and up to two cluster geometries. It is also what
   Embree (intersection filter functions) and Vulkan (any-hit shaders, or
   the candidate loop of `rayQuery`) offer, so the contract maps one to one.
3. **Finish the scene level in VITRAL.** `SimpleRaytracer` still loops over
   every body in `selectNearestThingInRayDirection` and in its shadow rays.
   Put the bodies in a `BinnedSahInstanceHierarchy`:
   - one entry per `SimpleBody`, with the body's own exact test in object
     space as the entry test;
   - the linear path kept for validation, selected through VITRAL's
     `RendererConfiguration`, which already selects the mesh acceleration
     method (`setMeshAccelerationMethod`).

   This is VK plan P2, and it is the CPU twin of the GPU TLAS.
4. **POV: adopt the VITRAL mesh bottom level as a filter.** POV's
   `bvhPlan.md` ranks a triangle BLAS as its best prospect; it is already
   VITRAL's `BinnedSahTriangleHierarchy`. It must restore the linear
   enumeration order among survivors, which is the POV rule that keeps
   exact ties. First, fix the composite world/local bounds defect that POV
   documents. Keep the flat top-level scan: it was measured as near-optimal
   for the scene sizes of the suite.
5. **Keep the flat binary tree contract as the only GPU format.** Every
   new builder writes it and every traversal (CPU, GLSL) reads it. The GPU
   copy is single precision: round the boxes outward when converting, and
   say so in the contract.
6. **Statistics:** VITRAL keeps two counter APIs:
   - `RaytraceStatistics`, static and switched by a property;
   - `RenderRayStatistics`, one instance per worker.

   Converge on per-worker instances before backends multiply, because every
   backend reports its own counters. The GPU counters of `gpu-compute`
   already have the same meaning.

Do not:

- write another hierarchy type for one application. POV's prospects table
  rules out OBB, k-DOP and kd-trees for good, measured reasons;
- let a GPU or Embree structure replace the VITRAL builder. The CPU builder
  is the reference, it is didactic, it runs in every port, and it feeds
  `gpu-compute`;
- change enumeration order inside a "pure filter" change. In POV and RPK
  that changes images through ties.

## 5. Ray query backends: CPU, Vulkan and Embree

The aim is to run the same raytracer, the same Galerkin visibility and the
same POV first-hit queries on different engines. A backend owns only the
intersection work; it does not shade.

### 5.1 The contract

In `render/rayQuery`:

- **A prepared scene**, built once from a `SimpleSceneSnapshot` (or from
  RPK's face table, or from POV's bake), with:
  - bottom levels of triangles (and later quads);
  - bottom levels of procedural primitives, each with a box and the
    VITRAL exact test;
  - instances with an object-to-world matrix and an index back to the
    application's record.

  This is what Vulkan BLAS / TLAS, Embree scenes and VITRAL's two-level BVH
  all are.
- **Batch queries**:
  - `closestHit(rays, hits)` and `anyHit(rays, occluded)` over arrays of
    ray records (origin, direction, `tMin`, `tMax`, mask, filter id);
  - hit records (`t`, instance, primitive, barycentric or primitive `u, v`).

  A single-ray call is a convenience built on top, for the CPU recursion.
- **Backends**:
  - `CpuRayQueryBackend` over `accelerationStructure`, double precision:
    the reference, in base;
  - `Embree4RayQueryBackend` in `cpp/embree4`;
  - `Vulkan14ComputeRayQueryBackend` (software traversal of the flat tree)
    and `Vulkan14RayQueryBackend` (`VK_KHR_ray_query`) in
    `cpp/vulkan14RayTracing`.

The hit record of a backend is deliberately poorer than VITRAL's `RayHit`.
The caller gets normal, UV, tangent and material by calling the geometry's
detail query on the winning primitive (`doExtraInformation`). That keeps
shading on the CPU side of the boundary for CPU renderers. It also means
every backend can use VITRAL's exact detail code.

### 5.2 Exactness classes

| Backend | Triangles | Procedural primitives | Expected gate |
| --- | --- | --- | --- |
| CPU | VITRAL `Triangle`, double | VITRAL exact test, double | Reference |
| Embree, user geometry | VITRAL test in a user-geometry callback | VITRAL test in the callback | Same images as the CPU if the boxes are rounded outward; verify |
| Embree, native triangles / quads | Embree, single precision, watertight | VITRAL callback | Bounded difference |
| Vulkan compute | GLSL port of the VITRAL test, single precision | GLSL mirror of the class | Bounded difference (RPK `gpuPlan.md` §4 discusses when it can be exact) |
| Vulkan ray query / pipeline | Hardware | Intersection shader mirror | Bounded difference |

### 5.3 Embree

Embree is the cheapest second backend: it is a C API, runs on the CPU, and
needs no device, no shader build and no read-back. Recommendation: **do
Embree right after the CPU backend**, to validate the contract before the
GPU work depends on it.

- Map the contract to Embree objects:
  - instances map to `RTC_GEOMETRY_TYPE_INSTANCE`;
  - triangle and quad bottom levels map to native geometries;
  - procedural primitives map to `RTC_GEOMETRY_TYPE_USER`, whose bounds and
    intersect callbacks call the VITRAL classes;
  - the candidate filter maps to Embree's filter functions.
- Threads stay VITRAL's: the parallel driver calls `rtcIntersect1` /
  `rtcOccluded1` (or the packet variants) from its own workers. Do not
  hand the render loop to Embree's task system.
- Keep Embree types out of every header outside `cpp/embree4`.
- For RPK, Embree's native quads are two triangles, not RPK's bilinear
  quadrilateral test. Use user geometry when an exact RPK comparison is
  needed.
- Embree 4 can also target Intel GPUs through SYCL. Leave that out of
  scope: Vulkan is the GPU path of this project.

### 5.4 Serial, parallel and GPU

The CPU drivers (serial and parallel tiles) stay the reference in every
program. Each GPU backend is an option beside them, as RPK's `gpuPlan.md`
already proposes (`-gr-visibility-backend cpu|vulkan-software|vulkan-rayquery`).

A batch API is not enough by itself for the GPU: the algorithm above it must
produce batches. That restructuring is the real work, and it pays off on the
CPU too:

- Whitted on the GPU needs the reflected and transmitted rays of one hit
  as two queued rays, not one payload (VK risk 2, recommendation R3);
- Galerkin needs breadth-first refinement waves (RPK `gpuPlan.md` G2);
- path tracing is naturally a wavefront.

VK's parametric mode already uses a wavefront tracer over work queues of
live rays (`vkCmdDispatchIndirect`). Make that the GPU pattern.

## 6. A family of raytracers in VITRAL

RPK's `RayTracer` interface has four implementations: `RayCaster`,
`RayMatter`, `StochasticRaytracer` and `BidirectionalPathRaytracer`. It
mixes three things:

- the pixel loop;
- the light transport;
- the access to the radiance method.

Its own header says it should become a real interface. Its inputs are
already plain values: a camera ray sampler, the radiance method, the tone
mapping context and the two values it consumes from the display options
(`smoothShading`, `backfaceCulling`). VITRAL's `SimpleRaytracer` is both
the pixel loop and the Whitted recursion, and `ParallelRaytracer`
duplicates the loop with workers.

Recommended shape, by composition:

```
Raytracer                    one image from a SimpleSceneSnapshot and a CameraSnapshot
  CameraRaySampler           camera rays, viewport positions and their inverse (exists)
  PixelDriver                serial | parallel tiles (today's SimpleRaytracer / ParallelRaytracer loops)
  PixelSampler               pixel center | stratified | quasi Monte Carlo   (VITRAL StratifiedSampling2D, lowDiscrepancySequences)
  PixelFilter                box | tent | normal                             (RPK BoxFilter, TentFilter, NormalFilter)
  Integrator                 radiance along one camera ray: the light transport algorithm
  RayQueryBackend            §5

Integrator family (siblings):
  RayCastingIntegrator         first hit, local shading, no secondary rays     (RPK RayCaster; RayMatter is a sampler/filter use)
  WhittedIntegrator            today's SimpleRaytracer recursion: kr, kt, Snell, ShadowTransmittance
  PathTracingIntegrator        unidirectional Monte Carlo, next event estimation   (RPK StochasticRaytracer)
  BidirectionalPathTracingIntegrator                                             (RPK BidirectionalPathRaytracer)
  PhotonMappingIntegrator      later                                              (RPK photonMap)
```

- `CameraRaySampler` is the one formula for camera rays. It copies the
  camera state when it is built, so the threads of one image can share it.
  `SimpleRaytracer` and the C++ RPK raytracers already use it:
  - `generateRay` for a pixel corner or a continuous viewport position;
  - `generateDirection` for the unit-depth direction of the Monte Carlo
    samplers;
  - `projectDirection`, the inverse, for the light-to-eye connections of
    bidirectional path tracing;
  - `getViewPlaneWidth` / `getViewPlaneHeight` for the pixel area.

  It also builds from a `CameraSnapshot`, which is what the GPU path
  receives (§9.1).
- Keep `SimpleRaytracer` and `ParallelRaytracer` as façades with their
  current API while the family grows. POV tests, VK and the examples use
  them, and the MIT scene images must stay `cmp`-identical.
- Put only `Raytracer`, the driver, the samplers, the filters, ray casting
  and Whitted in base. They are small, have no external dependency and are
  needed by every port and by the minimal kernel. The Monte Carlo
  integrators go to `globalIllumination`: they are large (RPK groups 63 to
  65 alone are about 130 source files), they need the radiometric material
  and emissive geometry, and in RPK they are still bound to `Patch` and
  `RadianceMethod`.
- The quasi Monte Carlo sequences are in VITRAL already
  (`mathCore/numericalAnalysis/lowDiscrepancySequences`, §1.3). Two sampling pieces
  are still in RPK:
  - the pseudo-random generator. The C++ and Turbo C++ ports call the C
    library's `drand48`, which Borland's library lacks; Java has
    `common/Random` and TypeScript `common/Random48`, written to reproduce
    it. The stochastic methods call it from many files (`Nondiff`,
    `Stochjacobi`, `Tracepath`, `SeedConfig`, the photon map, the
    stochastic and bidirectional raytracers). RPK's golden parity depends on the exact sequence (scene 12 needed
    glibc's unseeded state). Move one portable `drand48` generator to
    `mathCore/numericalAnalysis/monteCarlo` in the four ports, bit-identical to glibc,
    with an explicit state object (the parallel workers need their own);
  - `StratifiedSampling2D` (`raycasting/common`): jittered stratified
    sampling of the unit square, one sample per cell of an `nx` × `ny` grid
    with `nx · ny = N`. It is not a pixel sampler only: the stochastic
    raytracer also uses it for the scattered directions and for next event
    estimation, and the bidirectional one for the pixel. It is a Monte Carlo
    variance reduction technique, not a low-discrepancy sequence, so it goes
    to `mathCore/numericalAnalysis/monteCarlo`, beside the generators, and it moves
    with them: it draws from `drand48`, or in the parallel C++ and Java
    ports from a SplitMix64 hash of a per-pixel counter. Its uniform source
    becomes a parameter, with those two sources as implementations. The
    ports differ today (C++ passes a raw `uint64_t *`, Java has a
    `SampleIndex` class, Turbo C++ only uses `drand48`); align them on
    Java's shape first;
  - the pixel filters (`BoxFilter`, `TentFilter`, `NormalFilter`) of
    `raycasting/common`. They are the `PixelFilter` above, and they move
    with step 3, when VITRAL has a driver that uses them.
- **Prerequisite for the Monte Carlo integrators:** the radiometric
  material (`materialToVitralPlan.md` stages 2, 3, 5 and 6) and emissive
  surfaces as light sources. The current VITRAL lights (point, spot,
  directional, ambient) are enough for Whitted, not for global
  illumination.
- Whitted keeps `SimpleMaterial`, the heuristic model of OpenGL and of the
  existing reference images. Convert between the heuristic and the
  radiometric model explicitly, never silently (`materialToVitralPlan.md`
  §1.6).
- Display options stay out of the integrators. In RPK, `RpkConfiguration`
  holds the viewer's settings, including a VITRAL `RendererConfiguration`.
  Only the OpenGL viewer and the application read it. VITRAL's integrators
  should follow the same rule. Each integrator option is a constructor
  argument or a setter of that integrator, never a field of
  `RendererConfiguration`.

Do not:

- move an RPK integrator before it reads a VITRAL scene;
- make the integrator know which backend runs its rays;
- add a deep hierarchy of raytracer classes;
- give ray casting and Whitted different camera ray generation: both use
  `CameraRaySampler`, on the GPU too (VK P1.2).

## 7. Galerkin radiosity as diffuse global illumination, and the mixed solution

RPK's `vitralAlignmentPlan.md` already defines the path:

1. typed outputs for the SGL visibility passes;
2. a read-only face table and material bindings adapted from a VITRAL
   scene;
3. a Galerkin solver with instance-owned state;
4. publishing the solved radiance and rendering it from VITRAL.

This roadmap adds the destination and the consumer.

- **Destination:** `cpp/globalIllumination/radiosity/galerkin` (RPK group
  51, about 80 source files), not `base`. Base gets only what other
  algorithms reuse:
  - the face table adapter from `SimpleScene` (planar faces, dense indices,
    bindings);
  - the batched visibility query (RPK `gpuPlan.md` G2), which is the §5
    contract;
  - the cubature rules (done, `mathCore/numericalAnalysis/cubatureRules`).
- **Consumer contract:** a read-only `RadianceSolution` in base, with
  radiance at a face, surface coordinates and direction. It generalizes RPK
  `RadianceMethod::getRadiance` and is sampled from any camera (alignment
  plan step 4). RPK's `smoothShading` argument becomes the readout mode of
  the query: the element's constant value, or the value interpolated over
  the element. It has three consumers:
  1. **Display.** Raster the solution with OpenGL 4 or Vulkan (vertex
     colors or textures per face). Radiosity is view-independent, so this
     is the cheapest walk-through.
  2. **Mixed solution.** An integrator reads the solution instead of
     tracing further. RPK already does this:
     - `StochasticRaytracer` has `RayTracingRadMode::STORED_DIRECT`,
       `STORED_INDIRECT` and `STORED_PHOTON_MAP`;
     - scene 13 renders Random Walk radiosity through it.

     Keep these modes as options of `PathTracingIntegrator` over any
     `RadianceSolution`. With `STORED_INDIRECT`, the solution gives diffuse
     interreflection; the path tracer adds direct light, specular paths and
     visibility detail. This is the classic two-pass method (Wallace, Cohen
     and Greenberg 1987; Sillion and Puech 1989). Put those references in
     the code, as the other algorithms have theirs.
  3. **Whitted with radiosity ambient.** Replace the constant ambient term
     of `WhittedIntegrator` with the solution's diffuse radiance. This is
     the cheapest visible mixed result for the MIT and OBJ scenes once they
     carry radiometric materials.
- **Order:**
  1. Cornell box from VITRAL meshes, solved and displayed (alignment step
     4);
  2. the same solution through `STORED_INDIRECT`, compared with RPK
     scene 13;
  3. Whitted ambient.
- **GPU:** RPK `gpuPlan.md` alternative A (visibility offload) is the first
  GPU user of the §5 batch contract outside the raytracer, and Embree can
  run the same any-hit queries with its filter. Keep the software traversal
  as the exact GPU reference (gate T1 structural) before ray queries.

Do not:

- move Galerkin before its static state is gone. The remaining items are
  `GalerkinRadianceMethod::galerkinState`, the pools of `Shaft` and
  `LinkingClusteredStrategy`, the element lists of
  `ClusterCreationStrategy`, `Patch::patchId` and the static members of
  `RpkVertex` (RPK `designObjectives.md` M2);
- share RPK's `Scene` with VITRAL. Adapt VITRAL's scene into a prepared
  face table, as the alignment plan says;
- let the other three VITRAL ports block this. Their RPK counterparts
  remain the reference in Java, TypeScript and Turbo C++ until the owner
  decides to port the module (decision D4).

## 8. The MGF reader in VITRAL `io`

MGF belongs with VITRAL's other scene readers. rpkCpp `doc/mgfPlan.md`
(2026-12-08) prepared the C++ reader and moved it (step M8, 2026-12-09):
it is VITRAL's package `io/geometry/mgf`, beside `io/geometry/vrml`, 78
files (6 214 lines), with its 42 unit tests in `vitral_base_tests`. RPK
takes it in its subset and keeps only its own builder, 2 files
(`MgfRpkSceneBuilder`, in `io/mgfRpk` until 2026-12-11, now in
`scene/builder`). The Java port followed (rpkCpp
`doc/mgfPortsPlan.md` P-J1 and P-J2, 2026-12-09): VITRAL Java's
`io/geometry/mgf` (40 classes, the same 42 tests), whose trace on the 37
gate scenes is byte-identical to the C++ one. So did TypeScript (P-T1
and P-T2, 2026-12-09): VITRAL TypeScript's `io/geometry/mgf` in `base`
(39 modules, the same 42 tests) with `MgfFileIncludeResolver` in `fs`,
whose trace equals the C++ one on 36 of the 37 gate scenes; in the
hospital, 204 vertex normals differ in the last bits because V8's `cos`
(fdlibm, as Java's `StrictMath`) rounds cos(55°) one ulp away from glibc's.
Turbo C++ followed on 2026-12-16 (P-C1 and P-C2): VITRAL Turbo C++'s
`io/geometry/mgf`, the 78 C++ files under that port's rules (no STL,
identifiers of at most 31 characters, so four error codes and three header
guards are shorter there, and the DOS 8.3 name table), whose trace is
byte-identical to the C++ one. The same day the quarter circle divisions of
`MgfReaderConfiguration` were split into lights and reflectors (a light
tessellated otherwise keeps the power of the reflector tessellation), in the
four ports: the C++ package is now 6 377 lines, and every port runs the same
46 tests. Before the plan the reader was 69 files in three RenderPark
packages (`io/mgf` 26, `io/context` 40, `io/mgfBuilder` 3) and 5 886 lines;
it grew by the encapsulation (private state with getters and setters) and by
the data that the builder did not get before.

- **Public classes**, VITRAL's naming (as `ReaderObj` and its
  `_ReaderObj*` helpers):
  - the reader, `MgfReader::read(PersistenceElement *, name,
    MgfIncludeResolver *, const MgfReaderConfiguration &, MgfSceneBuilder *)`,
    with `MgfFileIncludeResolver` and the result codes of `MgfError`;
  - the model the caller receives through `MgfSceneBuilder`:
    `MgfMaterialDefinition`, which carries the full MGF material record
    (`MgfMaterial`, `MgfMaterialComponent` and `MgfColor`: values, xy and
    spectra, efficacy, roughness, the complex index, sides), and
    `MgfWarningReporter`;
  - `MgfMaterialConverter`, the explicit conversion of an MGF material into a
    VITRAL `PhongMaterial` that RPK uses (decision D7).
- **Internal classes**: the other 28 (56 files) take the `_` prefix
  (`_MgfInput`, `_MgfReaderState`, `_MgfColorRegistry`, the entity handlers
  and the tessellators).
- **Dependencies**: the package reaches only the `java` layer and VITRAL.
  Input goes through `PersistenceElement` (gzip through
  `GzipPersistenceElement`), and the primitives (sphere, cone, ring, prism,
  torus) tessellate with VITRAL classes.
- **Gates**: a trace builder (`testsuite/MgfReaderTrace`, `scripts/mgfTrace.sh`)
  writes every builder call with exact doubles, `scripts/mgfOracle.sh`
  compares diagnostics and statistics, and 42 GoogleTest unit tests check
  the specification, on 28 fixtures (`etc/mgfOracles`) and 9 corpus scenes.
  These tests are the base of VITRAL's unit tests for the reader.
- **Behavior** that changed by owner decision: CRLF files read as LF files;
  lines have no length limit; the name of `o` is its argument; `cxy`
  outside the spectral locus (official CIE 1931 table) is a warning, an
  error only in strict mode; `ies` gives a warning. The emittance goes from
  lumens to watts through the efficacy of its own color, as the "ed" page
  says (rpkCpp decision D6, 2026-12-09; the white efficacy is an option);
  the Phong exponent stays (0.6/α)², with the notes' 2/α² as an option
  (D7). Names carry the units where they matter
  (`getEfficacyInLumensPerWatt`, `WHITE_EFFICACY_LUMENS_PER_WATT`,
  `setBlackBodyTemperatureInKelvin`, `edInWattsPerSquareMeter`), in
  `Cie`, the tone maps and the reader of the four ports.

Recommendation:

1. **Keep parsing and building apart.** The parser keeps MGF syntax,
   contexts and transforms. The builder receives finished faces,
   vertices, materials and object scopes. This is the shape the four RPK
   ports have (rpkCpp `doc/rpkMgfSeparationPlan.md`), and the move below
   depends on it.
2. **Move the package `io/mgf` to `io/geometry/mgf`** (D9, settled). Done
   in C++ (`doc/mgfPlan.md` M8) and Java (`doc/mgfPortsPlan.md` P-J2); the
   TypeScript and Turbo C++ readers follow the C++ one, with its unit tests and fixtures (item 6). RPK keeps `MgfRpkSceneBuilder` and takes the rest
   from its subset; only its includes change. This half does not depend on
   the material work in progress (§1.4), and the corpus, `mgfTrace.sh` and
   `mgfOracle.sh` must give the same results, since the code is the same.
3. **Add a second builder that produces a `SimpleScene`:**
   - a `TriangleMesh` or planar `QuadMesh` body per MGF object;
   - MGF materials as radiometric materials, with CIE colors through
     VITRAL `Cie`;
   - emitters as emissive materials.

   It follows `ReaderObj`'s split into helper classes, and it is the input
   that §6 and §7 need. It waits for the material: `SimpleBody` holds a
   `SimpleMaterial` today, so a body cannot carry a radiometric material
   until the scene binding of `materialToVitralPlan.md` stage 5 exists.
4. **RPK then reads MGF through the `SimpleScene` builder** and gets its
   patches from the face table adapter of alignment step 2. Its own builder
   disappears.
5. Add MGF scenes to `RaytracingOfflineExample` and to the planned
   Cornell box example.
6. The corpus misses several MGF features (torus, prism, `fh`, `cmix`,
   `xf` arrays). Done: `doc/mgfPlan.md` added the fixtures and the unit
   tests that cover them.

The `.pov` format stays in POV. The parser builds VITRAL geometries
directly; that is the boundary `vitralPlan.md` §3 set, and it works.

## 9. The Vulkan 1.4 path

VK is the incubator. Its `vitralConvergencePlan.md` (phases P1 to P7) and
`vulkanReuseAnalysis.md` are the detailed plan. This section adds the
cross-program view and the order.

1. **Align VK with VITRAL's CPU raytracer before moving it.** These are VK
   phases P1 to P4, still open (the camera, for example, still goes through
   look-at matrices, and `.ray` input is commented out in
   `scripts/vitralSyncSeeds.txt`):
   - one material semantics (R1);
   - one local illumination (R2);
   - one recursion (R3);
   - one color pipeline (R4);
   - the camera rays of `CameraRaySampler`: push constants built from a
     `CameraSnapshot` (eye position, `getRightWithScale`,
     `getUpWithScale`, `getDir`), the fields `CameraRaySampler` copies,
     and the same formula in the shaders, instead of the inverse look-at
     and perspective matrices of `GlobalUniformsBuilder`;
   - a light buffer from the `Light` list;
   - `.ray` input through `ReaderMitScene`;
   - CPU modes (`--method=gpu|cpu`, `--parallel`), which need
     `SimpleRaytracer`, `ParallelRaytracer` and `CameraRaySampler` in VK's
     subset (they are not in it yet).

   The example then shows four views of one scene, in the spirit of
   `ShadersExample`:
   - CPU serial;
   - CPU parallel;
   - OpenGL 4 raster with the same Phong;
   - Vulkan (`rtx` or `gpu-compute`).

   The acceptance is PSNR and coverage per scene, frozen after calibration
   (VK P5).
2. **Move the module when the reuse analysis items are done.** The core /
   ray tracing split is checked (`checkVulkanCoreDependencies.sh`). The
   remaining items:
   - the compute pass helper;
   - multiple attachments;
   - barriers over several images;
   - deferred destruction;
   - the sampler of offscreen targets;
   - the CMake shader helper;
   - unit tests for the classes that do not need a device.

   Then copy `vulkan14/` to `cpp/vulkan14` and `cpp/vulkan14RayTracing` and
   the example to `testsuite/Vulkan14Examples`. VK switches to syncing it
   (VK decision D6). Fix the DGA catalog entry in the same change.
3. **Shaders.** Generic GLSL goes to VITRAL `etc/vulkanShaders/`:
   - the flat tree traversal;
   - one file per VITRAL geometry class (`sphere.glsl`,
     `infinitePlane.glsl`, then `box.glsl`, `cone.glsl`, ... in VK P6
     order);
   - `simpleBody.glsl` placement;
   - camera rays, the GLSL mirror of `CameraRaySampler`;
   - Whitted shading;
   - fullscreen and display encoding.

   Application shaders stay in the application:
   - POV pigments, normals and shading in POV's `etc/`;
   - the Galerkin kernel and form factor shaders in the
     `globalIllumination` module, if they are written.

   VITRAL's OpenGL 4 GLSL (`etc/glslShaders`) and the Vulkan GLSL implement
   the same Phong model. Keep them as mirrors checked by images, not as one
   shared source: GLSL 4.10 core has no `#include`.
4. **Scene to GPU records in one place.** `Vulkan14SimpleSceneRenderer`
   (VK P4.1) maps a `SimpleSceneSnapshot` to buffers, BLAS and TLAS through
   the §5 prepared scene. Then the Vulkan ray query backend and the Vulkan
   Whitted renderer share the upload.
5. **POV on the GPU.** POV's design objective 5 is a Vulkan version that
   matches its CPU image within an AE tolerance. Build it on the VITRAL
   module:
   - VITRAL geometry shaders and traversal;
   - POV's own material shaders;
   - a POV GPU bake beside `bakedScene`.

   Start with scenes without CSG. CSG needs every crossing of every leaf:
   Roth's interval combination in a compute pass with a bounded leaf count
   (VK P6). Decide after the simple primitives.
6. **RPK on the GPU.** Two parts:
   - `gpuPlan.md` alternative A for Galerkin visibility, on the §5 batch
     contract;
   - display of the radiosity solution through the Vulkan raster path
     (§7).

   The stochastic integrators come later, through the wavefront pattern.

Do not:

- put `Vulkan*` types in `base`;
- move application shaders into VITRAL;
- write a GLSL geometry that has no VITRAL class;
- move the module while VK is still its only user of a feature.
  `CrtSimulator` already shows which parts are general.

## 10. Sequence

Each step leaves every program working and passes its own gates. Steps on
different lines of the table can run in parallel.

| Step | Where | Content | Gate |
| --- | --- | --- | --- |
| 0 | DGA, docs | Group the new VITRAL files (174 orphans in `vitralCpp`, 171 in `povCpp1`, 27 in `vulkanSimple`, plus the two `numericalAnalysis` packages); commit the regrouping of the `renderpark*` catalogs; add a catalog entry for `CrtSimulator`; fix the stale notes of §11 | `analyze_grouping` runs for all projects with 0 red relations and 0 orphans |
| 1 | VITRAL | `accelerationStructure` consolidation and contract with candidate filter (§4.1–4.2); per-worker counters | `cmp` on MIT scenes; RPK corpus AE = 0 after subset refresh; POV goldens |
| 2 | VITRAL | Scene level instance hierarchy in `SimpleRaytracer` (§4.3) | Images identical with and without it; speed-up table |
| 3 | VITRAL | `Raytracer` family core: driver, samplers, filters, ray casting and Whitted on `CameraRaySampler`, with `SimpleRaytracer` / `ParallelRaytracer` façades (§6) | `cmp` on MIT scenes, serial = parallel |
| 4 | VITRAL | `RayQueryBackend` with the CPU backend, used by the Whitted integrator (§5) | Same as step 3 |
| 5 | VITRAL | `embree4` module, user geometry first, native triangles second (§5.3) | User geometry: same images (verify); native: bounded difference |
| 6 | VK, then VITRAL | VK P1–P4 (camera rays of `CameraRaySampler` first), reuse items, move of `vulkan14` (§9.1–9.2), Vulkan backends of step 4 | VK reference image; GPU vs CPU PSNR / coverage |
| 7a | VITRAL, then RPK | Move the MGF parser, contexts and builder interface to `io` in the four ports; RPK keeps only `MgfRpkSceneBuilder` (§8, item 2) | VITRAL unit tests on new fixtures; RPK corpus AE = 0; `mgfOracle.sh` identical to the RPK baseline |
| 7b | VITRAL, then RPK | `SimpleScene` builder for MGF; RPK reads through it (§8, items 3–4); needs stage 5 of step 8 | RPK corpus; `mgfOracle.sh` against the RPK baseline |
| 8 | VITRAL, RPK, POV | Radiometric material, stages 2–6 of `materialToVitralPlan.md`, reordered after the RPK material removal in progress (§1.4, D8) | As listed there |
| 9 | RPK, then VITRAL | Alignment plan steps 1–4, Galerkin into `globalIllumination`, `RadianceSolution`, Cornell box example (§7); the cubature rules are done | RPK corpus AE = 0; T4; Cornell box from two cameras |
| 10 | RPK, then VITRAL | Portable `drand48` generator (the sequences are done), then path tracing and bidirectional integrators, readout modes (§6, §7) | RPK scenes 10–17 AE = 0 (13 within its bound) |
| 11 | POV | Mesh bottom level as a filter (§4.4); any-hit shadows after the CSG first-hit fix | POV goldens byte-identical |
| 12 | POV, RPK | GPU versions on the VITRAL module (§9.5–9.6) | Bounded-difference gates, owner approved |

### 10.1 Progress and the next step

Done since the first review of 2026-12-07:

- the cubature rules (part of step 9) and the low-discrepancy sequences
  (part of step 10), in the four ports of VITRAL and of RPK (§1.3);
- RPK's display options in all four ports: `RpkConfiguration` holds VITRAL's
  `RendererConfiguration`;
- the subset mirrors: RPK checks against `77726d6ac`, VK's pruned copy is in
  sync with it, and POV lacks only the two new packages.

In progress elsewhere: the removal of RPK's material layer (§1.4).

Since 2026-12-09: step 7a is done in C++. rpkCpp `doc/mgfPlan.md` prepared
the MGF reader (one package with VITRAL's naming, a full material record,
trace, oracle and unit test gates) and moved it to VITRAL's
`io/geometry/mgf` (§8). Since 2026-12-16 step 7a is done in the four
ports: Java and TypeScript followed on 2026-12-09 and Turbo C++ on
2026-12-16 (rpkCpp `doc/mgfPortsPlan.md`).

Recommended next step before 2026-12-09: **step 7a, the MGF parser.** Reasons:

- it repeats the recipe that just worked, on code that already meets its
  precondition: the 69 files reach only the `java::` layer and VITRAL, in
  the four RPK ports;
- it does not touch materials, scenes or algorithms, so it runs beside the
  RPK material work. The only shared file is `MgfRpkSceneBuilder`, whose
  includes change; land 7a after that work commits its current slice, or
  agree on the include lines;
- it is the largest shrink available without changing an algorithm: 69 of
  RPK's 501 files (about 14 %);
- it gives VITRAL the input of §6 and §7 (MGF scenes, the Cornell box), and
  it leaves step 7b waiting only for the material binding.

Its cost was the tests: `doc/mgfPlan.md` wrote the fixtures of §8 (item 6)
and 42 unit tests against RPK's reader; they move with it.

In parallel, with no conflict with either line of work, VITRAL can take step
2 (the scene-level instance hierarchy in `SimpleRaytracer`). It does not
shrink any program, but it is the CPU twin of the GPU top level and the
first user of §4.2's contract. Do not start step 8 or the `drand48` generator
of step 10 until the RPK material work lands: both touch the same files.

## 11. Inconsistencies found during this review

- VITRAL `doc/flatBinaryTreeContract.md` and `doc/bvhPlan.md` refer to the
  Vulkan compute path as if it were in VITRAL. It lives in VK's staging
  copy, which RPK `gpuPlan.md` §4 also notes. Say so until the move.
- VITRAL `cpp/README.md` says radiosity and global illumination "are being
  brought in (they are not in this port yet)". That stays true until step
  9; link this document from there.
- VK `doc/vitralConvergencePlan.md` P1.2 asks the GPU for the rays of
  `SimpleRaytracer::generateRay`. That method is now
  `CameraRaySampler::generateRay`, which builds from a `CameraSnapshot`.
- POV `README.md` still describes a "local `raycasting` extension" and
  `vitral_raycasting`, which `vitralImplementation.md` and the audit say
  are gone. POV `doc/bvhPlan.md` cites `src/environment/geometry/surface/TriangleMesh.cpp`,
  now a VITRAL class. POV `designObjectives.md` says Vulkan 1.3; VK
  targets 1.4.
- RPK `designObjectives.md` still describes the pre-split layout (the
  engine in `cpp/base/src/main/vsdk`, `VoxelGrid`, `Statistics`), although
  the engine is in `rpkBase/` and those classes were replaced or moved. It
  also lists `toolkit/mathCore/numericalAnalysis` (quasi Monte Carlo) as an RPK
  package, which is now VITRAL's.
- RPK `doc/rpkMgfSeparationPlan.md` has two status notes that disagree.
  The note at the top says binary scene persistence is gone. The status
  line below it still reads "S0–S7 done ..., not committed yet" and calls
  the binary-format steps S8–S11 planned.
- The RPK Java, TypeScript and Turbo C++ ports now take
  `RendererConfiguration` from their VITRAL subset through `RpkConfiguration`,
  as the C++ port does, but they still have their own `scene/Camera`. The
  C++ port uses VITRAL's `Camera` and `CameraRaySampler`.
- VK's latest commit (`0586e7b`) deleted `VITRAL_UPSTREAM` from the tree,
  but `scripts/syncVitral.sh` still writes it and reports "recorded none".
  The VITRAL revision of VK's copy can only be found by trying revisions
  with `--check`. Either commit the file again or record the pin as POV does
  (`base/VITRAL_SOURCE`).
- VITRAL `doc/materialToVitralPlan.md` says "No code has been changed", and
  its stage order (split in VITRAL first, RPK adopts after) no longer
  matches what RPK is doing (§1.4).

## 12. Decisions for the owner

| # | Question | Recommendation |
| --- | --- | --- |
| D1 | Optional sibling module `globalIllumination` for Galerkin and the Monte Carlo integrators, or everything in `base`? | Module: base stays small and portable, and the module can be cpp-only at first |
| D2 | Rename `boundingVolumeHierarchy` + `spatialIndex` to one `accelerationStructure` package now? | Yes, before the other ports copy the layout and before new users |
| D3 | Embree before Vulkan as the second ray query backend? | Yes: it validates the contract at low cost |
| D4 | Do the Java, TypeScript and Turbo C++ ports of VITRAL get the `globalIllumination` module, or do the RPK ports remain their reference? | RPK ports remain the reference until the cpp module is stable; base contracts (§4–§6) are ported normally |
| D5 | Gate of the Embree user-geometry path: exact (AE = 0) or bounded? | Try exact; fall back to bounded only with a measured reason |
| D6 | First mixed-solution target: Whitted with radiosity ambient, or path tracing with `STORED_INDIRECT`? | `STORED_INDIRECT` first, because RPK scene 13 gives a reference image; Whitted ambient next |
| D7 | MGF material mapping: radiometric only, or also a converted `SimpleMaterial` for OpenGL and Whitted? | Radiometric as the source of truth plus an explicit converter (stage 5 of the material plan). The reader side is done: it delivers the MGF record, and `MgfMaterialConverter` makes RPK's `PhongMaterial` (`doc/mgfPlan.md` M4) |
| D8 | After RPK depends directly on `PhongMaterial` and `PhongLobe` (§1.4), does VITRAL still split `PhongMaterial` into `RadiometricMaterial`, `PhongScattering` and `PhongEmission` (material plan stage 3)? | Decide when that work lands, from what RPK still needs from the views. If the split stays, do it as one mechanical change in VITRAL and RPK together, with the RPK corpus as its gate; stage 5 (scene binding) is what unblocks step 7b either way |
| D9 | Where does the MGF reader go: `io/geometry/mgf` or `io/scene/mgf`? | `io/geometry/mgf`: VITRAL has no `io/scene`, and its other scene readers that carry materials (`ReaderMitScene`, `Reader3ds`, `ReaderObj`) are in `io/geometry`; decide before step 7a, since the four ports copy the path. **Settled: `io/geometry/mgf`** (rpkCpp `doc/mgfPlan.md`) |
