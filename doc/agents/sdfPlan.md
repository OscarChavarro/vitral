# Signed distances and raymarching: notes for whoever changes them

The C++ port draws scenes by raymarching with nine methods, in the CPU and in
the GPU, over the signed distance of every closed solid. It is complete except
for the choice of the default values, which needs times measured on a free
machine. The Java, TypeScript and Turbo C++ ports have none of it. What a user
needs, with the table of solids, methods, options and references, is in
[../sdf.md](../sdf.md).

## What exists

| Part | Where |
|---|---|
| Distance query | `Geometry::signedDistance`, `getSignedDistanceQuality`, `getSignedDistanceSpread`, `prepareSignedDistance`, `doSignedDistanceInformation`, `isSignedDistanceConvex`, `signedAdvance`; the same on `SceneSolid`, `CsgTree` and `CsgOperandView` |
| Fields with bounds | `environment/geometry/element`: `LipschitzField`, `IntervalField`, `SignedDistanceQuality` |
| Sampled distances | `VoxelDistanceField`, `PolyhedralDistanceField`, beside their solids |
| CSG by regions | `environment/scene/csg/CsgRegionGrid` |
| Separation of hit and shading | `environment/scene/SceneIntersector`, its factory, `PreparedSceneIntersector` |
| Marching | `render/raymarching`: `RaymarchingIntersector` (all the methods), `RayRootSearch` with `LipschitzRaySearch` and `IntervalRaySearch`, `SurfaceOctree`, `SimpleRaymarcher`, `ParallelRaymarcher`, `RaymarchingConfiguration`, `RaymarchingMethod` |
| GPU | `cpp/vulkan14`, package `simpleRaymarcher`; `VulkanVoxelAccelerationStructure`; shaders in `etc/vulkanShaders/sdf` and `integrators/simpleRaymarcher` |
| Scene Editor | `Viewport::RENDER_MODE_CPU_SDF` and `RENDER_MODE_GPU_SDF`; `Scene` holds the configuration; `MCPViewportTools` |
| Tests | `cpp/base/src/test`: `render/raymarching`, `*SignedDistanceTest`, `VoxelDistanceFieldTest`, `CsgRegionGridTest`; `cpp/vulkan14`: `VulkanSimpleRaymarcherTest` |

### Rules

- **Nothing is replaced.** Each method stays selectable, so that the image of 1989
  and that of 2022 can be compared. A later method that is not better stays, but
  is not the default.
- **Each file cites its paper** in the `References:` block of its header, with the
  section or equation where it is used, and says where it departs from it. The
  departures are documented there and not here.
- **A geometry without a distance is not drawn**, and is reported. A cone
  without its caps is a 2D object and has none.
- **Serial or parallel is a number of threads, and the method is an option.**
  Neither is another render mode.

### Contracts and invariants

Distance:

- The sign agrees with `classifyPoint` away from the surface. The magnitude never
  exceeds the real distance, and two points do not differ by more than their
  separation, except by the factor `getSignedDistanceSpread` (blobs and
  polynomials find their distance with a relative error of up to 20 %).
- `signedDistance` is `const` and writes nothing: the threads share the geometry.
  What needs preparation is computed by `prepareSignedDistance` before they start,
  and is `Unsupported` until then. `SimpleRaymarcher::prepareSignedDistances`
  does it for a scene.
- `isSignedDistanceConvex` must be exact: the methods jump to the tangent plane of
  a convex solid, with the slope of the last two distances. This is what makes
  floors and horizons cheap.
- `signedAdvance` never returns a step that changes the side of the ray. On a flat
  face the slope of the distance is only rounding error, so the bound includes that
  error.
- The distance transform of voxels is exact (separable squared distance): the ones
  of [ROSE1966] and [JONE2006] can exceed the Euclidean distance. The interpolated
  value is divided by the largest slope of the volume. The normal is the mean of
  the unit gradients of the eight nearest cells ([HANS2022] 3.2). Past the last
  samples there is no function: the ray is cut to them.
- `PolyhedralDistanceField` compares the faces with those of its copy, because the
  nodes of a solid do not notify their changes. Faces are polygons with holes, and
  vertices are joined by position.

Marching:

- The start of a secondary ray has the error of the method. A start as near to a
  surface as that error is on the surface, and the ray is on the side where it
  goes; that crossing is not a hit (`findStartSide`). A start next to the bounding
  box counts too, because after a total reflection it may be outside.
- Tolerances follow the straight distance to the eye at each position, and not
  the length of the path.
- Every step that may be too long is checked at the next position, also the one
  that ends at the end of the ray.
- A surface that two bodies share, such as the coincident sides of the lake and
  the terrain of `heightfield_terrain`, is a tie: each method may choose either.
- `ParallelRaymarcher` gives the image, the depth and the counters of the serial
  one with any number of threads.

GPU:

- The shader reads the scene from tables; only another combination of types of
  solid compiles a new one ([REIN2011] generates a shader for each scene).
- The drivers expand every call: the marching loops are state machines that call the
  distance of the scene from one place. More calls multiply the compile time.
- In double precision every depth is that of the CPU. The precise methods give its
  colors too; `fixed-step`, `unbounding-spheres` and `enhanced-sphere-tracing`
  differ at edges, because they stop near the surface and there the two choose the
  operand of a CSG hit, and the normals of cones and tori, in other ways.
- In a `float`, every tolerance includes four roundings of the largest coordinate
  that takes part, with the center of the body.
- The voxel cells are found by ray queries when the device has them; the hits are
  those of the walk along the grid.

Regions of CSG:

- The expression of a cell is valid only in it, so the advances of
  `segment-tracing` go from cell to cell.
- A convex solid has no far field: its distance would not be convex.
- A solid without a finite box has no grid. The CPU builds it, up to 64 cells in
  the longest side.

### Verification

The image of a method is compared with that of the raytracer on the same scene,
which must have only solids with a distance. A pixel is different when a channel
changes by more than 8 of 255. The methods that stop on the surface have none in
most scenes of `etc/geometry/mitscenes`, and 9 of 2073600 in `balls`. The larger
counts are explained:

- `heightfield_terrain`, 1553 of 307200 pixels: ties of the lake and the terrain.
- `sdf/blob`, 6 pixels: the closed solution of the quartic in the raytracer misses
  grazing crossings where the field does change of sign.
- `sdf/polyhedra`, 22 pixels: the raytracer widens each face by 2e-5, so a ray may
  hit outside the solid at an edge. `balls_featured_object`, 154, for the same reason.
- `csg_sculpture_pov` is not used to compare: its evaluator keeps the inner
  surfaces of a union, and a distance only describes the solid.
- `VoxelVolume` is compared between methods, not with the raytracer.

The counters of the programs are independent of the machine. Distance evaluations
per ray, with shadows, reflection and refraction, that support the advice of
`sdf.md`:

| Scene | `sphere-tracing` | `planar-` | `segment-tracing` |
|---|---|---|---|
| `csg_lens` | 12.7 | 9.1 | 6.5 |
| `blob_molecule` | 20.4 | 14.8 | 8.6 |
| `poly_surfaces` | 59.3 | 36.0 | 25.2 |
| `quadric_saddle` | 240.7 | 140.3 | 17.8 |
| `sdf/glass` | 34.6 | 19.7 | 13.5 |

They support the defaults of the factors: planar relaxation 0.9 (with 1 the
rounding undoes many steps, and `csg_lens` goes back to 13.0) and amplification 2
(more than 5 is bad for polynomials, whose bound is loose far away). With three
levels of regions, `sdf/csg_regions`, of 74 leaves, evaluates 4.5 operands per ray
and not 245.3 with sphere tracing, and 3.0 and not 94.5 with segments.

## Limits

- `PolyhedralDistanceField` needs a surface that does not cross itself, so a solid
  with parts that overlap (`PolyhedralBoundedSolid::merge`) is not handled.
- `ReaderMitScene` rejects `voxels n` over a solid without a containment test
  (`Torus` among them), and as an operand of a CSG.
- The space pruning of `guaranteed-intersections` and `interval-arithmetic` is only
  in the CPU. It changes the speed and not the image.
- With regions, a convex CSG solid evaluates more operands with
  `segment-tracing` when convexity is off.
- The counters print a CSG solid as one evaluation, so they do not show the gain of
  the regions.
- The matrix of `VulkanSimpleRaymarcherTest` does not include `sdf/csg_regions`.
  Without regions its colors differ from those of the CPU in 0.8 % of the pixels
  with `fixed-step` and 0.6 % with `unbounding-spheres`, over the 0.5 % that the
  test allows. The probable cause, not checked, is the choice of the operand at its
  many edges.

## Future work

### 1. Times and default values

`RaymarchingConfiguration` starts with `unbounding-spheres` and without regions.
The counts favor `segment-tracing` (`analytic-voxels` with voxels), but an evaluation
costs more in one method than in another, so times decide.

1. On a machine without other work, measure the nine methods with
   `RaytracingOfflineExample` (1, 2, 4... threads, minimum of several images) and
   `VulkanWhittedRaytracer` (single precision), over `balls`, `balls_torus`,
   `csg_lens`, `csg_sculpture`, `blob_molecule`, `poly_surfaces`,
   `quadric_saddle`, `heightfield_terrain` and all of `sdf/`.
2. Measure the regions with levels 0 to 3, with the time to build the grid apart: it
   is made again with each edition of the solid.
3. Choose the default method and levels in `RaymarchingConfiguration`, and update the
   help of both programs, the generated part of their READMEs
   (`scripts/usageDocs.sh --refresh`) and `sdf.md`.

Done when the defaults are justified by a table here, with its machine, and the
tests pass with them.

Decide with the same numbers, and leave out what does not pay: sharing the start of the
rays between neighbor pixels ([BALI2018] section 4), and a shadow query for the voxel
hardware that returns no position ([HANS2022]).

### 2. Test of `sdf/csg_regions` in the GPU

Add the scene to the matrix of `VulkanSimpleRaymarcherTest`. First check the cause
above: with a fine tolerance (`setClarityProportion(1e-7)`, as in
`ApproachesTheCpuWithAFineTolerance`) no color must change.

### 3. Port to Java, TypeScript and Turbo C++

None of the classes of the table exists there. What they already have:
`ImplicitSolid` with `encloseField`, `FloatingInterval`, `CsgTree`, `VoxelVolume`,
`BinnedSahHierarchy`, `ReaderMitScene` and `RenderRayStatistics`. Follow the order in
which each step can be tested, first complete in Java:

1. `SceneIntersector`, its factory and `PreparedSceneIntersector`, taken out of
   `SimpleRaytracer`, with the switches of shadows, reflection and refraction. The
   raytraced images must not change in any pixel.
2. The distance query on `Geometry` and `SceneSolid`; sphere, half-spaces and the
   solids with a profile; `CsgTree`; their tests.
3. `RaymarchingConfiguration`, `RaymarchingMethod`, `RaymarchingIntersector` with
   `fixed-step`, `unbounding-spheres` and `sphere-tracing`; the serial and the
   parallel marchers.
4. `LipschitzField`, `IntervalField`, the root searches and the octree.
5. `HeightFieldSolid`, `VoxelDistanceField`, `PolyhedralDistanceField`; the
   words `voxels`, `tube` and `arrow` of `ReaderMitScene`, which only C++ has.
6. The other methods, and `CsgRegionGrid`.
7. The options in `RaytracingOfflineExample` and the CPU mode of the Scene Editor.

The GPU part stays in C++, which is the only port with Vulkan. In Turbo C++, C++98
without exceptions, and a row in `turboc/scripts/mappings_83.csv` for each long
name.

Done, for each port, when its tests are those of C++ and the depth and color of
the scenes of `sdf/` are those of the C++ port, with every method.
