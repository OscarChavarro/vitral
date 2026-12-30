# What Vitral shares with povCpp, rpkCpp and simpleRaytracer

The three programs build against Vitral (`VITRAL_HOME`), without copies of it.
The geometry, the queries, the acceleration structures, the material model of
RenderPark, Galerkin radiosity and the GPU modules are in Vitral. The
stochastic integrators, the pixel filters and the scene language of each
program are not. This document says what is shared, what stays out and why, and
what is left to share.

## What exists

| In Vitral | Ports | Used by |
|---|---|---|
| `java::` layer, linear algebra, images, `Camera`, `CameraRaySampler` | 4 | all |
| Geometry, CSG, acceleration structures ([bvhPlan.md](bvhPlan.md)) | 4 | all |
| Prepared scene and ray queries ([genericRaytracerPlan.md](genericRaytracerPlan.md)) | 4 | povCpp, rpkCpp |
| Solid textures (`media/solidTexture`) | 4 | povCpp |
| `PhongMaterial`, `PhongLobe`, `ScatteringFrame` | 4 | rpkCpp |
| Reader of MGF (`io/geometry/mgf`) | 4 | rpkCpp |
| Cubature rules, low discrepancy sequences, `Rand48`, `SplitMix64Sequence`, `StratifiedSampling2D` (`mathCore/numericalAnalysis`) | 4 | rpkCpp |
| `render/sampling`: multiple importance sampling, path vertices | 4 | rpkCpp |
| Tone mapping (`common/color/toneMapping`) | 4 | rpkCpp |
| Galerkin radiosity with clusters and discontinuity meshing (`render/globalIllumination/galerkin`) | 4 | rpkCpp |
| Galerkin on the GPU ([gpuGalerkinPlan.md](gpuGalerkinPlan.md)) | C++ | rpkCpp |
| Vulkan modules for other integrators ([vulkan.md](../vulkan.md)) | C++ | povCpp, rpkCpp |
| Comparison of images (`scripts/imageSimilarity.py`) | | GPU checks of Vitral, povCpp and rpkCpp |

`Niederreiter63` is not in Turbo C++, which has no 64 bit integers.

### What stays in each program, and why

| Program | Keeps |
|---|---|
| povCpp | Its scene language, materials, pigments, normals, layers and shaders; its tolerances and its rule for grazing rays; the bounds of quadrics with infinite sides, because in the scenes of Vitral they would give a finite box to no body |
| rpkCpp | Options, viewer, corpus, `MgfRpkSceneBuilder`; the stochastic and bidirectional raytracers, the photon map and the stochastic radiosity methods; the pixel filters |
| simpleRaytracer | Its two programs and its own `vulkan14`, of which `cpp/vulkan14` is the maintained version |

- **CSG has two forms on the GPU.** povCpp evaluates conditions at each crossing
  with the rules of POV; Vitral has Roth and crossing membership, of any number
  of leaves. Without the rules of POV they answer the same, and what they share
  is about 15 lines.
- **There are three definitions of the primary ray.** They round differently,
  so joining them would change images.
- **Ties at equal distance** are decided differently in the hierarchy of planar
  faces, in its hardware version and in the scene traversal. The images depend
  on it: do not merge them.

### Rules to move something

1. Only what two programs use, or what is a missing side of a class that Vitral
   already has.
2. Prepare it inside the program until it depends only on `java::` and Vitral;
   add it to Vitral in the four ports, with its tests; delete it from the
   program. What uses only `base` needs the four ports; Vulkan needs only C++.
3. Never together with a change of behaviour. povCpp: 108 identical scenes.
   rpkCpp: its corpus with its golden images, and its times. Vitral:
   `checkGoldenImages.sh`.
4. No external dependency in `base`: optional modules, beside it.
5. No virtual call in the hot records. Families of siblings composed with
   strategies, not chains of subclasses.
6. An algorithm receives values, never the configuration of a viewer.

## Limits

- `Geometry::getMinMax` returns a `double*` in C++; `getBounds` with
  `GeometryBounds` is the typed alternative.
- There are several counters of rays: `RaytraceStatistics` (static, enabled by a
  property), `RenderRayStatistics` and `RaytraceCounters` (per thread) and
  `GeometryStatistics`.
- Nothing builds a `SimpleScene` from an MGF file.
- No program of Vitral solves radiosity; only its tests do.

## Future work

In order of value:

1. **MGF to `SimpleScene`.** A second `MgfSceneBuilder` that makes a mesh body
   per MGF object, with its materials and emitters. It needs scenes that accept
   any material ([commonMaterialPlan.md](commonMaterialPlan.md), item 2). Check:
   scenes of the corpus of rpkCpp seen in `RaytracingOfflineExample`, with the
   same number of faces as there.
2. **An example of radiosity**: a Cornell box solved with `GalerkinSolver` and
   seen from two cameras ([commonMaterialPlan.md](commonMaterialPlan.md), item 3).
3. **The stochastic integrators.** Path tracing, bidirectional path tracing and
   photon maps, from rpkCpp `raycasting`. They need radiometric materials and
   emissive surfaces in the scene, so items 1 and 2 go first. Shape:
   - a driver of pixels (serial or parallel), a sampler of the pixel, a pixel
     filter, and an integrator that gives the radiance of one camera ray;
   - ray casting and Whitted as the first integrators, with `SimpleRaytracer`
     and `ParallelRaytracer` as facades that do not change;
   - box, tent and normal filters move in this step, with their shader,
     because only now would Vitral take several samples per pixel.

   Check: the images of rpkCpp cases 10 to 17, within the limits of its scripts.
4. **One set of counters** per thread, added at the end, instead of the static
   `RaytraceStatistics`, in the four ports.
5. **`getBounds` instead of `getMinMax`** in the callers, and then remove the
   array.
6. **Embree as another backend**, in an optional module `cpp/embree4`: bodies as
   user geometry with the exact test of Vitral, threads of Vitral. Check: the
   same images as the CPU. An interface of backends is written only then, with
   two implementations behind it.
7. **simpleRaytracer**: use `cpp/vulkan14` and delete its own `vulkan14`, or
   close it, since `VulkanWhittedRaytracer` and `CrtSimulator` are already in
   `cpp/testsuite/Vulkan14Examples`. Decision of the owner.
8. **povCpp**: use the hierarchy of `TriangleMesh` as a filter for its meshes,
   keeping the order of its linear loop; adopt the `--gpu` names of
   [gpuCommonOptions.md](../gpuCommonOptions.md), as the Scene Editor.
