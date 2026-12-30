# Computing on the GPU with Vulkan 1.4 (C++ port)

`cpp/vulkan14` moves three computations of Vitral to the GPU:

| Computation | Class | The same on the CPU |
|---|---|---|
| [Raytracing](#raytracing) [\[WHIT1980\]](references/%5BWHIT1980%5D_AnImprovedIlluminationModelForShadedDisplay.pdf) | `VulkanSimpleRaytracer` | `SimpleRaytracer` |
| [Raymarching](#raymarching) of signed distances [\[HART1996a\]](references/%5BHART1996a%5D_SphereTracingAGeometricMethodForTheAntialiasedRayTracingOfImplicitSurfaces.pdf) | `VulkanSimpleRaymarcher` | `SimpleRaymarcher` |
| [Galerkin radiosity](#galerkin-radiosity) [\[COHE1993\]](references/%5BCOHE1993%5D_RadiosityAndRealisticImageSynthesis.pdf) | `VulkanLinkEvaluator`, `VulkanLightTransport` | `GalerkinSolver` with threads |

Only the C++ port has it, where CMake finds the Vulkan 1.4 SDK; the other
modules never include a Vulkan header. The shaders are in `etc/vulkanShaders`.

## What the three have in common

- **The CPU is the reference.** The shaders repeat the operations of the CPU over
  flat tables copied from its objects, and the tests compare both.
- **Single and double precision.** The shaders are written with `real`, and
  compiled twice. Results use `float`; `double` exists to tell rounding apart
  from errors.
- **Two ways to find what a ray hits.** `gpu-compute` walks the hierarchies of
  Vitral in a compute shader, with core Vulkan only; `rtx` uses the ray tracing
  hardware. Each computation says below what the hardware does in it.
- **Short submissions.** The work is given in pieces of some tens of milliseconds,
  because the same GPU draws the desktop.

The simulated cathode ray tube of `CrtSimulator` and of `Sketchpad` is apart: the
package `crt` draws the frames of `CrtDisplay` (`cpp/base`,
`vsdk/toolkit/media/crt`), and `VulkanCrtRenderer::setSurround` puts an image,
such as a panel, around the tube.

## Raytracing

The images are those of `SimpleRaytracer`.

### Parts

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

- **Geometry modules know nothing about illumination.** Each one answers
  closest hit, any hit, all crossings and point classification in the
  coordinates of its class, over the records that the comment at its top
  describes. The interval of `t` always comes from the caller. The contract is
  at the top of `geometryTables.glsl`, and a module is added to the macros of
  `geometryDispatch.glsl` and to `VulkanGeometryPackers`. Another integrator
  includes the same modules with its own shading, as povCpp does.
- **Two methods, one integrator.** `gpu-compute` walks the hierarchies of
  Vitral in a compute shader, with core Vulkan only. `rtx` gives the bounded
  bodies to the ray tracing hardware: meshes as triangles, everything else as
  boxes whose intersection shader is the geometry module. The illumination is
  the same file in both.
- **One kernel, not a wavefront.** The integrator is one shader with an explicit
  stack, and not separate kernels joined by queues, because the colors of each
  level are clamped before the level above uses them, as in the CPU: the state
  of a path is a stack and not one throughput. The parametric mode of the
  example does use wavefront kernels.
- **Only what the scene has is compiled**: a pipeline is specialized with the
  geometry types of the scene. The first time that a combination is seen the
  driver compiles it, which took up to 76 s; later runs take it from its cache.
  A program can keep its own: `VulkanComputeDevice` does it.

### Geometries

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

### Performance

Milliseconds to trace one image: 72 threads of the CPU (2 x Xeon Gold 6154)
against a GeForce RTX 3060, best of 5. A sample of the scenes:

| Scene | Size | CPU | `rtx` | `gpu-compute` | CPU / best GPU |
|---|---|---|---|---|---|
| balls | 1920x1080 | 157 | 12.0 | 10.1 | 16 |
| balls_cowobj | 1280x720 | 552 | 5.4 | 5.3 | 104 |
| balls_featured_object | 1280x720 | 4769 | 9.0 | 9.3 | 530 |
| csg_lens | 640x480 | 777 | 2.3 | 1.6 | 485 |
| glass_lens | 640x480 | 13 | 1.6 | 1.3 | 10 |
| poly_surfaces | 640x480 | 318 | 6.5 | 7.7 | 49 |
| prism_csg | 800x450 | 1084 | 2.2 | 2.4 | 493 |
| 31 scenes, total | | 11007 | 92 | 78 | 141 |

Each scene is first prepared, copied to the device and given its pipeline. That
takes about 0.25 s with `rtx` and 0.15 s with `gpu-compute`, or several seconds
(up to 76) when the driver has not compiled that pipeline before.

## Raymarching

`VulkanSimpleRaymarcher` is `VulkanSimpleRaytracer` with other rays: the
illumination, the tables and the passes are the same, and the bodies are found by
advancing along each ray with their signed distances. The methods, their options
and which one to use are in [sdf.md](sdf.md); the nine of them run on the GPU.

### Parts

```text
integrators/simpleRaymarcher/simpleRaymarcher.comp    the integrator
  -> integrators/simpleRaytracer/                     lights, materials, secondary rays
  -> sdf/raymarching.glsl                             the march of one body
       sdf/rayRootSearch.glsl                         isolation of roots [KALR1989], [MITC1990]
       sdf/voxelCells.glsl                            voxels solved in their cells [HANS2022]
  -> sdf/distanceDispatch.glsl                        contract of the distances
       sdf/xxxDistance.glsl                           one module per solid
       sdf/csgRegions.glsl                            constructive solids by regions [BARB2025]
```

### How it works

- **Each body is marched alone, inside its box.** The hierarchy of the scene
  leaves out the bodies that the ray does not reach. In [\[REIN2011\]](references/%5BREIN2011%5D_InteractiveModelingOfImplicitSurfacesUsingADirectVisualizationApproachWithSignedDistanceFunctions.pdf), section 4.2,
  there is one distance, the minimum of those of all the objects.
- **A distance module reads the tables of its geometry module.** It gives the
  distance, and the solids that are a field also give its gradient, its Lipschitz
  bounds and its intervals. Voxels and polyhedra add tables of their own: the
  samples of the distance, and the pseudonormals that give the side [\[BAER2005\]](references/%5BBAER2005%5D_SignedDistanceComputationUsingTheAngleWeightedPseudonormal.pdf).
- **No shader is written for a scene**, as [\[REIN2011\]](references/%5BREIN2011%5D_InteractiveModelingOfImplicitSurfacesUsingADirectVisualizationApproachWithSignedDistanceFunctions.pdf) does. The solids are data, so
  an edit compiles nothing; only a new combination of types of solid does. The
  method is a constant of the pipeline.
- **The march is a state machine** that asks for the distance in one place of its
  loop. The drivers expand every call, and more calls multiply the time to compile.
- **It is always a compute shader.** The hardware has one use: with
  `analytic-voxels`, ray queries find the cells of a volume of voxels that have
  surface. Without it the shader walks the grid, with the same hits.
- **Regions of constructive solids** are built by the CPU (`CsgRegionGrid`): the
  shader reads the short expression of the cell where the point is.

Bodies without a distance, such as meshes, are not drawn, and
`getUnsupportedFeatures` names them.

### Use

```bash
cd cpp/testsuite/Vulkan14Examples/VulkanWhittedRaytracer
./run.sh --raymarching segment-tracing --compare output/sdf ../../../../etc/geometry/mitscenes/balls.ray
```

From code, `setConfiguration` takes the `RaymarchingConfiguration` of the CPU, before
`setScene`.

### Agreement with the CPU

In double precision every depth is the one of the CPU, and so are the colors of
the methods that stop on the surface. `fixed-step`, `unbounding-spheres` and
`enhanced-sphere-tracing` stop near it, and differ at some edges. In single
precision a distance is not known better than the rounding of the coordinates it
comes from, so each tolerance includes that rounding: a small object far from the
origin, or a sphere of large radius used as a floor, is found with less precision.
`VulkanSimpleRaymarcherTest` checks it. There are no published times yet.

## Galerkin radiosity

The Jacobi iterations of the hierarchical Galerkin solver ([\[COHE1993\]](references/%5BCOHE1993%5D_RadiosityAndRealisticImageSynthesis.pdf),
[\[SILL1995b\]](references/%5BSILL1995b%5D_AUnifiedHierarchicalAlgorithmForGlobalIlluminationWithScatteringVolumesAndObjectClusters.pdf)) run on the device: it computes the links, decides which ones to refine,
transports the light and keeps the solution. The host keeps the hierarchy of
elements, refines it and sends what changed.

### Stages of an iteration

| Stage | Where | Shader | One invocation or work group for |
|---|---|---|---|
| Oracle: which links of the last iteration must be refined | GPU | `galerkinOracle.comp` | eight links |
| Subdivision of the elements, and pairs that it creates | CPU | | |
| Shadow rays, form factors [\[BEKA1996\]](references/%5BBEKA1996%5D_ErrorControlForRadiosity.pdf), error and oracle of each pair | GPU | `galerkinLinks.comp` | a pair of elements |
| Storage of the new links | CPU and GPU | `galerkinLinkCopy.comp` | a link |
| Gather: each element adds the light of its links | GPU | `galerkinGather.comp` | a receiver |
| Push and pull along the hierarchy | GPU | `galerkinHierarchy.comp` | an element of a level |

The second and third stages repeat, breadth first, until the oracle accepts every pair.
It is valid because a Jacobi iteration only reads the radiance of its start, so the
order in which the links are evaluated does not matter. `VulkanLinkEvaluator` has
the third stage and `VulkanLightTransport` the other ones of the GPU; the second
works beside the first, over its table of elements.

Only the shadow rays depend on the method: `gpu-compute` walks a
`BinnedSahHierarchy` of the faces [\[WALD2007\]](references/%5BWALD2007%5D_OnFastConstructionOfSAHBasedBoundingVolumeHierarchies.pdf), and `rtx` uses ray queries.

### Use

```cpp
VulkanLinkEvaluator evaluator(&device);          // A VulkanComputeDevice
evaluator.create(faces, faceIndices, hierarchy, faceBounds);
VulkanLightTransport transport(&device, &evaluator);
transport.create();                              // Both return false, with getProblem, if they can not
solver.setLinkEvaluator(&evaluator);
solver.setLightTransport(&transport, false);     // false: the radiance stays on the device
// ... iterations of GalerkinSolver ...
solver.readSolution();                           // Copies it to the elements of the host
```

`setLinkEvaluator` alone leaves the light transport on the CPU. A shader takes the
radiance without a copy from `VulkanLightTransport::getRadianceDescriptor`. rpkCpp is
the program that uses them, with `--gpu`; its options are those of
[gpuCommonOptions.md](gpuCommonOptions.md).

### Agreement with the CPU

- In double precision the links and every coefficient of the radiance are those
  of the CPU, bit for bit, in `VulkanLinkEvaluatorTest`. In the scenes of rpkCpp at
  most one shadow ray in ten million differs with `rtx`: its boxes are larger, so it
  tests a face whose box the CPU discards, and a ray that passes it by less than the
  tolerance of its edges hits it. In `gpu-compute` a few rays of the classroom differ
  too, for a cause not known.
- In single precision, the default, a face whose plane passes through an end of a
  ray does not hide it, because rounding would decide it at random. At most
  0.035 % of the pixels differ from those of the CPU by more than 1 %.
- `precise` arrays are not used: the shader compiler of the NVIDIA driver 595.112
  crashes with them.

### Performance

Seconds of the solver: 72 threads of the CPU (2 x Xeon Gold 6154) against a GeForce
RTX 3060, with `rtx`. Scenes of rpkCpp:

| Scene | Links | CPU | Single | Double |
|---|---|---|---|---|
| corridor | 3.5 M | 11.2 | 3.7 | 6.3 |
| classroom | 4.2 M | 10.2 | 3.5 | 6.2 |
| soda | 21.9 M | 53.8 | 17.3 | 44.8 |

The host is the bound: in soda the device works 6 of the 17 seconds. Opening the
device takes 0.5 to 1 s, so small scenes gain nothing.

### What stays on the CPU

Gauss-Seidel and Southwell iterations, which are serial by nature; clusters that are
not isotropic; shaft culling, importance and solving without clusters. A program
that asks for them with the GPU gets a message, not a silent change. The rest of the
limits and the future work are in [agents/gpuGalerkinPlan.md](agents/gpuGalerkinPlan.md).

## Modules for other integrators

povCpp and rpkCpp have their own integrators over these parts, which know
nothing about their scenes. Shaders are of `etc/vulkanShaders`; a comment at
the top of each one says what the program defines before including it.

| Shader | Answers as | CPU side |
|---|---|---|
| `geometry/planarFaces.glsl` | `PlanarFaceTable` and the parameters of the hit | `VulkanPlanarFacePacker` |
| `geometry/planarFaceHierarchy.glsl` | any and closest hit over a `BinnedSahHierarchy` [\[WALD2007\]](references/%5BWALD2007%5D_OnFastConstructionOfSAHBasedBoundingVolumeHierarchies.pdf), with excluded faces | `VulkanPlanarFacePacker` |
| `geometry/planarFaceRayQueries.glsl` | the same with the ray tracing hardware | `VulkanPlanarFaceAccelerationStructure` |
| `numericalAnalysis/rand48.glsl` | the sequence of `erand48` of POSIX, with jumps ahead | |
| `numericalAnalysis/splitMix64.glsl` | `SplitMix64Sequence` [STEE2014], `StratifiedSampling2D` | |
| `material/scatteringArithmetic.glsl`, `material/phongScattering.glsl` | the scattering of `PhongMaterial` without transmission [LAFO1994] | `VulkanPhongMaterialPacker` |
| `camera/cameraRays.glsl` | `CameraRaySampler` | `VulkanCameraRayPacker` |
| `globalIllumination/galerkinBasis.glsl` | `BasisQuadGalerkin`, `BasisTriGalerkin` | written by `cpp/vulkan14/scripts/galerkinBasis.py` (`--check`) |

`geometry/faceExclusions.glsl` is how a ray names the faces that it does not
hit; a program can replace it.

`VulkanLinkEvaluator` and `VulkanLightTransport` are a complete use of these modules.

The modules repeat the operations of the CPU in its order (`precise`), so that in
double precision an integrator can give the image of the CPU bit for bit.

`VulkanComputeDevice` opens the session of such a program: it checks what the
chosen precision and method need, picks the variant of each shader and keeps
the compiled ones in the cache of the user. The options of these programs are
those of [gpuCommonOptions.md](gpuCommonOptions.md), which also describes how
the session measures and limits its memory. A program that can be built without
this module declares an interface of its own with two implementations, one of
them for builds without Vulkan that only says so (`DeviceRaytracerAbsent` of
povCpp, `DeviceStagesAbsent` of rpkCpp); CMake picks one.

**Solid textures** are modules too: `etc/vulkanShaders/solidTexture` has the
noise, the patterns, the bumps and the projections of images of
`media/solidTexture`, over the tables of `VulkanSolidTextureTables`. The
images of `SimpleRaytracer` do not use them.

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
- `VulkanSimpleRaymarcherTest` and `VulkanLinkEvaluatorTest`: raymarching and Galerkin
  radiosity against the CPU.
- `VulkanPlanarFaceTest`, `VulkanTransportTest`: the modules for other
  integrators against the CPU. `VulkanComputeDeviceTest`: variants and cache.
- `scripts/imageSimilarity.py`: the metrics and the rule with which
  `checkSimilarity.sh` and the `testVulkan.py` of povCpp and rpkCpp accept an
  image. Each program keeps its own limits, with their reasons.
- `VulkanWhittedRaytracer/scripts/checkSimilarity.sh`: the scenes of
  `etc/geometry/mitscenes`, in four modes, against the CPU, with frozen limits
  per scene. The images of the CPU are the golden ones of
  `RaytracingOfflineExample`.

In double precision the images of the raytracer match the CPU: no more than
isolated pixels differ, except in `heightfield_terrain`. In single precision the pixels that
differ by more than 8/255 are at most 0.009 %, on silhouettes and shadow
borders. The exception is `heightfield_terrain` (0.62 %): its terrain and its
water box end on the same vertical planes, and rounding decides which of the
two coincident faces is seen.

A ray that leaves a surface starts after a tolerance that grows with the
coordinates of the point *and* with the distance from the body to the origin
of its geometry. Without the second term, a sphere of radius 1000 used as a
floor shadows itself in single precision.

## Limits

- Verified and measured on Linux with an NVIDIA GeForce RTX 3060. On macOS the
  example programs choose MoltenVK, with `gpu-compute`; the images have not been
  compared there. Windows has not been tried.
- Animated or edited scenes are rebuilt completely; the acceleration
  structures are not refitted.

## References

- [\[WHIT1980\]](references/%5BWHIT1980%5D_AnImprovedIlluminationModelForShadedDisplay.pdf) Whitted, T. "An Improved Illumination Model for Shaded Display",
  Communications of the ACM 23(6), 1980.
- [\[COOK1982\]](references/%5BCOOK1982%5D_AReflectanceModelForComputerGraphics.pdf) Cook, R., Torrance, K. "A Reflectance Model for Computer
  Graphics", ACM Transactions on Graphics 1(1), 1982.
- [HORM2006] Hormann, K., Floater, M. "Mean Value Coordinates for Arbitrary
  Planar Polygons", ACM Transactions on Graphics 25(4), 2006.
- [LAFO1994] Lafortune, E., Willems, Y. "Using the Modified Phong Reflectance
  Model for Physically Based Rendering", Report CW 197, K.U. Leuven, 1994.
- [STEE2014] Steele, G., Lea, D., Flood, C. "Fast Splittable Pseudorandom
  Number Generators", ACM SIGPLAN Notices 49(10), 2014.
- [\[WALD2007\]](references/%5BWALD2007%5D_OnFastConstructionOfSAHBasedBoundingVolumeHierarchies.pdf) Wald, I. "On fast Construction of SAH-based Bounding Volume
  Hierarchies", IEEE Symposium on Interactive Ray Tracing, 2007.
- [YUKS2022] Yuksel, C. "High-Performance Polynomial Root Finding for
  Graphics", Proceedings of the ACM on Computer Graphics and Interactive
  Techniques 5(3), 2022.
- [\[HART1996a\]](references/%5BHART1996a%5D_SphereTracingAGeometricMethodForTheAntialiasedRayTracingOfImplicitSurfaces.pdf) Hart, J. "Sphere Tracing: A Geometric Method for the Antialiased Ray
  Tracing of Implicit Surfaces", The Visual Computer 12, 1996.
- [\[KALR1989\]](references/%5BKALR1989%5D_GuaranteedRayIntersectionsWithImplicitSurfaces.pdf) Kalra, D., Barr, A. "Guaranteed Ray Intersections with Implicit
  Surfaces", SIGGRAPH '89 Proceedings, 1989.
- [\[MITC1990\]](references/%5BMITC1990%5D_RobustRayIntersectionWithIntervalArithmetic.pdf) Mitchell, D. "Robust Ray Intersection with Interval Arithmetic",
  Graphics Interface '90, 1990.
- [\[BAER2005\]](references/%5BBAER2005%5D_SignedDistanceComputationUsingTheAngleWeightedPseudonormal.pdf) Baerentzen, J., Aanaes, H. "Signed Distance Computation Using the Angle
  Weighted Pseudonormal", IEEE TVCG 11(3), 2005.
- [\[REIN2011\]](references/%5BREIN2011%5D_InteractiveModelingOfImplicitSurfacesUsingADirectVisualizationApproachWithSignedDistanceFunctions.pdf) Reiner, T., Mueckl, G., Dachsbacher, C. "Interactive Modeling of
  Implicit Surfaces Using a Direct Visualization Approach with Signed Distance
  Functions", Computers & Graphics 35(3), 2011.
- [\[HANS2022\]](references/%5BHANS2022%5D_RayTracingOfSignedDistanceFunctionGrids.pdf) Hansson-Soderlund, H., Evans, A., Akenine-Moller, T. "Ray Tracing of
  Signed Distance Function Grids", Journal of Computer Graphics Techniques 11(3), 2022.
- [\[BARB2025\]](references/%5BBARB2025%5D_LipschitzPruningHierarchicalSimplificationOfPrimitiveBasedSDFs.pdf) Barbier, W. et al. "Lipschitz Pruning: Hierarchical Simplification of
  Primitive-Based SDFs", Computer Graphics Forum 44(2), 2025.
- [\[COHE1993\]](references/%5BCOHE1993%5D_RadiosityAndRealisticImageSynthesis.pdf) Cohen, M., Wallace, J. "Radiosity and Realistic Image Synthesis",
  Academic Press Professional, 1993.
- [\[SILL1995b\]](references/%5BSILL1995b%5D_AUnifiedHierarchicalAlgorithmForGlobalIlluminationWithScatteringVolumesAndObjectClusters.pdf) Sillion, F. "A Unified Hierarchical Algorithm for Global Illumination
  with Scattering Volumes and Object Clusters", IEEE TVCG 1(3), 1995.
- [\[BEKA1996\]](references/%5BBEKA1996%5D_ErrorControlForRadiosity.pdf) Bekaert, Ph., Willems, Y. "Error Control for Radiosity", Eurographics
  Rendering Workshop, 1996.
- Khronos Group. Vulkan 1.4 Specification.
