# Raytracing on the GPU with Vulkan 1.4 (C++ port)

`cpp/vulkan14` renders the scenes of Vitral on the GPU, with the images of the
raytracer of the CPU (`SimpleRaytracer`). Only the C++ port has it, where CMake
finds the Vulkan 1.4 SDK; the other modules never include a Vulkan header.

## Where it comes from

The support library (context, memory, images, pipelines, acceleration
structures, swap chain) and the programs `VulkanWhittedRaytracer` and
`CrtSimulator` were written as the separate project *simpleRaytracer*, which
traced OBJ meshes, and spheres and planes in a parametric mode. They moved here
unchanged in behavior. The packages `session`, `preparedScene` and
`simpleRaytracer`, and the shaders of `etc/vulkanShaders/geometry` and
`etc/vulkanShaders/integrators`, were written in Vitral over them.

## Parts

```text
SimpleSceneSnapshot                         etc/vulkanShaders/
  -> VulkanPreparedScene                      geometry/xxx.glsl     one module per geometry
       packers/VulkanXxxPacker                geometry/body.glsl    placements and constructive solids
       flat tables (numbers, integers,        geometry/sceneTraversal.glsl
       geometries, hierarchies, bodies)       integrators/simpleRaytracer/
  -> VulkanShadingTables                        localShading.glsl   lights, materials, maps
       materials, lights, images                whitted.glsl        [WHIT1980] without recursion
  -> VulkanSimpleRaytracer                      softwareQueries.glsl, hardwareQueries.glsl
```

`VulkanSimpleRaymarcher` is `VulkanSimpleRaytracer` with other rays: it finds the
bodies with their signed distances, by the modules of `etc/vulkanShaders/sdf`
(one per solid, whose contract is in `distanceDispatch.glsl`) and
`integrators/simpleRaymarcher`. It is always made by compute shaders. The bodies
without a distance, such as the meshes, are left out and reported. See
[sdf.md](sdf.md), phase 12.

The simulated CRT of `CrtSimulator` and of `Sketchpad` is apart: the package
`crt` draws the frames of `CrtDisplay` (`cpp/base`, `vsdk/toolkit/media/crt`), and
`VulkanCrtRenderer::setSurround` puts an image, such as a panel, around the
tube.

- **Geometry modules know nothing about illumination.** Each one answers
  closest hit, any hit, all crossings and point classification in the
  coordinates of its class, over the records that the comment at its top
  describes. The interval of `t` always comes from the caller. The contract is
  at the top of `geometryTables.glsl`, and a module is added to the macros of
  `geometryDispatch.glsl` and to `VulkanGeometryPackers`. Another integrator
  includes the same modules with its own shading, as povCpp does.
- **Solid textures** are modules too: `etc/vulkanShaders/solidTexture` has the
  noise, the patterns, the bumps and the projections of images of
  `media/solidTexture`, over the tables of `VulkanSolidTextureTables`. The
  images of `SimpleRaytracer` do not use them.
- **Two methods, one integrator.** `gpu-compute` walks the hierarchies of
  Vitral in a compute shader, with core Vulkan only. `rtx` gives the bounded
  bodies to the ray tracing hardware: meshes as triangles, everything else as
  boxes whose intersection shader is the geometry module. The illumination is
  the same file in both.
- **One kernel, not a wavefront.** The plan asked for separate kernels joined
  by queues. The integrator is one shader with an explicit stack because the
  colors of each level are clamped before the level above uses them, as in the
  CPU, so the state of a path is a stack and not one throughput. The older
  parametric mode of the example keeps the wavefront kernels.
- **Single and double precision.** The shaders are written with `real`, and
  compiled twice. Images use `float`; `double` (compute only) exists to tell
  rounding apart from errors.
- **Only what the scene has is compiled**: a pipeline is specialized with the
  geometry types of the scene. The first time that a combination is seen the
  driver compiles it, which took up to 76 s; later runs take it from its cache.
  A program can keep its own: `VulkanComputeDevice` does it.
- **Short submissions.** The image is traced in tiles of about 30 ms, because
  the same GPU draws the desktop.

## Modules for other integrators

povCpp and rpkCpp have their own integrators over these parts, which know
nothing about their scenes. Shaders are of `etc/vulkanShaders`; a comment at
the top of each one says what the program defines before including it.

| Shader | Answers as | CPU side |
|---|---|---|
| `geometry/planarFaces.glsl` | `PlanarFaceTable` and the parameters of the hit | `VulkanPlanarFacePacker` |
| `geometry/planarFaceHierarchy.glsl` | any and closest hit over a `BinnedSahHierarchy` [WALD2007], with excluded faces | `VulkanPlanarFacePacker` |
| `geometry/planarFaceRayQueries.glsl` | the same with the ray tracing hardware | `VulkanPlanarFaceAccelerationStructure` |
| `numericalAnalysis/rand48.glsl` | the sequence of `erand48` of POSIX, with jumps ahead | |
| `numericalAnalysis/splitMix64.glsl` | `SplitMix64Sequence` [STEE2014], `StratifiedSampling2D` | |
| `material/scatteringArithmetic.glsl`, `material/phongScattering.glsl` | the scattering of `PhongMaterial` without transmission [LAFO1994] | `VulkanPhongMaterialPacker` |
| `camera/cameraRays.glsl` | `CameraRaySampler` | `VulkanCameraRayPacker` |
| `globalIllumination/galerkinBasis.glsl` | `BasisQuadGalerkin`, `BasisTriGalerkin` | written by `cpp/vulkan14/scripts/galerkinBasis.py` (`--check`) |

`geometry/faceExclusions.glsl` is how a ray names the faces that it does not
hit; a program can replace it.

`VulkanLinkEvaluator` (`computeShaders/galerkinLinks.comp`) is a complete use of
them: for the refinement of the Galerkin solver
(`GalerkinSolver::setLinkEvaluator`), the shadow rays, coupling coefficients,
error and oracle of many pairs of elements, one work group for each pair. The
elements stay on the device. It has the four variants. In double precision it
aims at the links of the CPU, and gives them bit for bit in its tests; in the
scenes of rpkCpp at most one shadow ray in ten million differs. One cause is known: `rtx` has
larger boxes, so it tests a face whose box the CPU discards, and a ray that passes it by
less than the tolerance of its edges hits it. In single precision, a face
whose plane passes through a point does not hide it.

`VulkanLightTransport` (`GalerkinSolver::setLightTransport`) works beside it and
with its elements. The links, the radiance and the hierarchy stay on the device,
which asks the oracle about the links that exist (`galerkinOracle.comp`), gathers
the light, one invocation for each receiver that adds it in the order of the CPU
(`galerkinGather.comp`), and pushes and pulls it level by level
(`galerkinHierarchy.comp`). The host keeps its own hierarchy and links, refines
them, and sends what changed. It does not have the radiance until
`GalerkinSolver::readSolution`; a shader or a copy takes it from
`getRadianceDescriptor`. In double precision every coefficient of the radiance is
the one of the CPU, bit for bit, in its tests. `precise` arrays are not used: the
shader compiler of the NVIDIA driver 595.112 crashes with them.

They repeat the operations of the CPU in its order (`precise`), so that in
double precision an integrator can give the image of the CPU bit for bit.

`VulkanComputeDevice` opens the session of such a program: it checks what the
chosen precision and method need, picks the variant of each shader and keeps
the compiled ones in the cache of the user. The options of these programs are
those of [gpuCommonOptions.md](gpuCommonOptions.md), which also describes how
the session measures and limits its memory. A program that can be built without
this module declares an interface of its own with two implementations, one of
them for builds without Vulkan that only says so (`DeviceRaytracerAbsent` of
povCpp, `DeviceStagesAbsent` of rpkCpp); CMake picks one.

## Geometries

| Class | Traced as |
|---|---|
| `Sphere`, `InfinitePlane`, `PlanarHalfSpace`, `Box`, `Cone`, `Tube`, `Torus`, `Arrow`, `Prism`, `QuadricSurface` | their own surface |
| `PolynomialSurface`, `BlobSolid` | roots of their polynomials along the ray, by [YUKS2022] |
| `HeightFieldSolid`, `VoxelVolume` | walks over a pyramid of blocks |
| `ParametricBiCubicPatch`, `SubdividedBezierPatch` | the grids of the CPU |
| `TriangleMesh`, `QuadMesh`, `TriangleStripMesh`, `ElevationGridSurface`, `FunctionalExplicitSurface` | triangles, as in the CPU |
| `PolygonMesh`, `ExtrusionSurface`, `Polygon2D`, `PolyhedralBoundedSolid` | planar polygons |
| `CsgBody` | crossings of its leaves and their membership code, with both evaluators; at most 64 crossings per ray, or 64 per leaf in solids of more than 32 leaves, which keep nothing for each leaf |

`Md2Mesh`, `Triangle` and `PlanarFace` are not `Geometry` classes, and
`ImplicitSolid` and `HalfSpace` are abstract: a subclass with its own field in
C++ has no shader. A body whose class has no module is traced through its
export to `PolyhedralBoundedSolid`, and the log says so; without that export
the scene is not rendered, and `getUnsupportedFeatures` names the bodies.

`RendererConfiguration::setUsePolygonalApproximationOnGpu` (off by default)
asks for that export in every solid that has it. The leaves of the
constructive solids and the infinite solids keep their surfaces.

## Scene editor

The menu of the title of each viewport has the render mode *GPU: Raytracing
(Vulkan 1.4)*, the polygonal approximation and the method. They are added by
the C++ editor (`GpuRaytracingMenu`) and not in `etc/gui`, because the editors
of the other ports share those files. The mode is presented by the 2D canvas,
as the raytracer of the CPU, with the same camera controllers, progressive
resolution and gizmos; saving the image of a viewport uses its mode. The copy
of the scene in the device is kept while only the camera changes, and rebuilt
after an edit.

Without a Vulkan 1.4 device the items are disabled and the first one tells the
reason; a scene that the GPU can not trace, or an error of the device, falls
back to the CPU with a message. The mode *GPU: Raymarching (signed distances,
Vulkan 1.4)* works in the same way (`SdfRenderMenu`), with the marching method of
the CPU mode. The Vulkan loader must be installed to run an
editor that was built with the SDK. The GTK 4, framebuffer and kernel variants
do not have these modes.

## Verification

- `cpp/vulkan14/src/test`: each geometry against the CPU over sets of rays
  (random, grazing, tangent, from inside and from the surface, in constructive
  solids), and images and depth buffers.
- `VulkanPlanarFaceTest`, `VulkanTransportTest`: the modules for other
  integrators against the CPU. `VulkanComputeDeviceTest`: variants and cache.
- `scripts/imageSimilarity.py`: the metrics and the rule with which
  `checkSimilarity.sh` and the `testVulkan.py` of povCpp and rpkCpp accept an
  image. Each program keeps its own limits, with their reasons.
- `VulkanWhittedRaytracer/scripts/checkSimilarity.sh`: the 31 scenes of
  `etc/geometry/mitscenes`, in four modes, against the CPU, with frozen limits
  per scene. The images of the CPU are the golden ones of
  `RaytracingOfflineExample`.

In double precision the 31 images match the CPU: no more than isolated pixels
differ, except in `heightfield_terrain`. In single precision the pixels that
differ by more than 8/255 are at most 0.009 %, on silhouettes and shadow
borders. The exception is `heightfield_terrain` (0.62 %): its terrain and its
water box end on the same vertical planes, and rounding decides which of the
two coincident faces is seen.

A ray that leaves a surface starts after a tolerance that grows with the
coordinates of the point *and* with the distance from the body to the origin
of its geometry. Without the second term, a sphere of radius 1000 used as a
floor shadows itself in single precision.

## Performance

Milliseconds, 2026-12-25, on an otherwise idle machine: 72 threads of the CPU
against a GeForce RTX 3060. The offline program is `RaytracingOfflineExample
--parallel --no-save` (best of 3), whose clock advances in steps of about
50 ms; the other columns are the best of 5 traces. *Load* is the preparation
of the scene, its copy to the device and the creation of the pipeline, once
per scene. With pipelines that the driver had not compiled yet, that load was
of 4 to 76 s.

| Scene | Size | Offline program, CPU | CPU, trace only | `rtx` | `gpu-compute` | CPU / best GPU | Load `rtx` | Load `gpu-compute` |
|---|---|---|---|---|---|---|---|---|
| balls | 1920x1080 | 206 | 157.0 | 12.0 | 10.1 | 16 | 244 | 143 |
| balls_cowobj | 1280x720 | 606 | 551.7 | 5.4 | 5.3 | 104 | 256 | 154 |
| balls_featured_object | 1280x720 | 5262 | 4769.4 | 9.0 | 9.3 | 530 | 250 | 146 |
| balls_torus | 1280x720 | 456 | 389.0 | 4.8 | 4.2 | 93 | 248 | 147 |
| bezier_patches | 640x480 | 154 | 112.4 | 1.8 | 1.6 | 70 | 252 | 149 |
| blob_molecule | 640x480 | 454 | 352.5 | 2.7 | 2.4 | 147 | 259 | 158 |
| box_offsets | 640x480 | 104 | 26.0 | 1.5 | 1.2 | 22 | 251 | 146 |
| bumpMapping | 1280x720 | 54 | 31.3 | 4.7 | 3.7 | 8 | 446 | 393 |
| cow | 320x320 | 154 | 145.3 | 1.1 | 1.0 | 145 | 253 | 148 |
| csg_lens | 640x480 | 1005 | 776.5 | 2.3 | 1.6 | 485 | 248 | 146 |
| csg_sculpture | 640x480 | 805 | 689.6 | 2.4 | 2.9 | 287 | 249 | 149 |
| csg_sculpture_pov | 320x240 | 404 | 207.9 | 1.0 | 1.0 | 208 | 237 | 146 |
| csg_union_pov | 640x480 | 705 | 471.0 | 1.7 | 1.4 | 336 | 250 | 147 |
| cubemap | 640x480 | 54 | 17.9 | 1.5 | 1.6 | 12 | 266 | 3708 |
| glass_lens | 640x480 | 54 | 13.3 | 1.6 | 1.3 | 10 | 245 | 142 |
| halfspace_sloped | 640x480 | 53 | 16.3 | 1.6 | 1.3 | 13 | 247 | 143 |
| heightfield_terrain | 640x480 | 104 | 67.1 | 1.7 | 1.5 | 45 | 248 | 145 |
| object | 640x480 | 104 | 65.1 | 10.2 | 1.9 | 34 | 7847 | 175 |
| performanceTest | 640x480 | 55 | 2.6 | 1.4 | 1.3 | 2 | 248 | 144 |
| poly_surfaces | 640x480 | 405 | 317.9 | 6.5 | 7.7 | 49 | 262 | 163 |
| prism_csg | 800x450 | 1206 | 1084.2 | 2.2 | 2.4 | 493 | 254 | 149 |
| quadmesh_test | 800x600 | 455 | 438.7 | 2.4 | 2.0 | 219 | 254 | 142 |
| quadric_cylinder | 640x480 | 54 | 14.1 | 1.5 | 1.3 | 11 | 245 | 143 |
| quadric_ellipsoid | 640x480 | 55 | 11.6 | 1.5 | 1.2 | 10 | 247 | 142 |
| quadric_hyperboloid | 640x480 | 54 | 15.6 | 1.5 | 1.2 | 13 | 246 | 142 |
| quadric_pair | 640x480 | 54 | 23.2 | 1.5 | 1.4 | 17 | 247 | 144 |
| quadric_paraboloid | 640x480 | 55 | 14.4 | 1.5 | 1.2 | 12 | 243 | 143 |
| quadric_rotated_ellipsoid | 640x480 | 55 | 11.5 | 1.5 | 1.4 | 8 | 248 | 142 |
| quadric_saddle | 640x480 | 54 | 11.8 | 1.5 | 1.3 | 9 | 244 | 142 |
| sboard | 320x320 | 54 | 10.1 | 1.0 | 1.1 | 10 | 245 | 142 |
| test | 320x320 | 254 | 192.0 | 1.1 | 1.2 | 175 | 248 | 143 |
| **Total** | | 13548 | 11007 | 92 | 78 | 141 | | |

## Limits

- Tested on Linux with one NVIDIA GeForce RTX 3060. The Windows and macOS
  (MoltenVK) builds have not been tried.
- Animated or edited scenes are rebuilt completely; the acceleration
  structures are not refitted.

## References

- [WHIT1980] Whitted, T. "An Improved Illumination Model for Shaded Display",
  Communications of the ACM 23(6), 1980.
- [COOK1982] Cook, R., Torrance, K. "A Reflectance Model for Computer
  Graphics", ACM Transactions on Graphics 1(1), 1982.
- [HORM2006] Hormann, K., Floater, M. "Mean Value Coordinates for Arbitrary
  Planar Polygons", ACM Transactions on Graphics 25(4), 2006.
- [LAFO1994] Lafortune, E., Willems, Y. "Using the Modified Phong Reflectance
  Model for Physically Based Rendering", Report CW 197, K.U. Leuven, 1994.
- [STEE2014] Steele, G., Lea, D., Flood, C. "Fast Splittable Pseudorandom
  Number Generators", ACM SIGPLAN Notices 49(10), 2014.
- [WALD2007] Wald, I. "On fast Construction of SAH-based Bounding Volume
  Hierarchies", IEEE Symposium on Interactive Ray Tracing, 2007.
- [YUKS2022] Yuksel, C. "High-Performance Polynomial Root Finding for
  Graphics", Proceedings of the ACM on Computer Graphics and Interactive
  Techniques 5(3), 2022.
- Khronos Group. Vulkan 1.4 Specification.
