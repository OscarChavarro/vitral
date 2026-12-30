# Acceleration structures on the CPU

Vitral answers ray queries over triangle meshes, over transformed instances
and over any primitives given by boxes, with a binary BVH, a uniform grid or
brute force. The three give the same hits. The classes exist in the four ports.
What is left is to use them in two loops that are still linear, and to unify
two parallel abstractions.

## What exists

Two packages of `environment/geometry`, on the CPU, without threads and
without third-party code.

`boundingVolumeHierarchy`, the level of the meshes:

- `BinnedSahHierarchy`: the only BVH builder of Vitral, a binned SAH
  [WALD2007] over boxes: 12 bins, leaves of `maximumLeafSize` entries (4 by
  default), depth of at most 30, nearest child first. Its header lists the
  deviations from the paper. Its output is the format of
  [flatBinaryTreeContract.md](../flatBinaryTreeContract.md), which the Vulkan
  compute path uploads.
- `TriangleAccelerationStructure`: the structure of one mesh, with
  `BinnedSahTriangleHierarchy` and `GridTriangleHierarchy`.
- `TriangleMeshGroup`: a hierarchy over the boxes of its meshes.
- `BinnedSahInstanceHierarchy`: transformed instances of bottom levels
  (object box and matrix, leaves of 1), the CPU form of a Vulkan TLAS.
- `TriangleMeshAccelerationMethod`: `BRUTE_FORCE`, `WALD2007_BINNED_SAH`
  (default) and `VOXEL_GRID`. `RendererConfiguration::setMeshAccelerationMethod`
  selects it; in `RaytracingOfflineExample`,
  `--mesh-acceleration bruteforce|wald2007|voxel`.

`spatialIndex`, the generic service:

- `SpatialIndex`: closest and any hit over primitives given by boxes, with the
  exact test of the caller. Implementations: `BinnedSahSpatialIndex`
  [WALD2007], `GridSpatialIndex` [SNYD1987] with `SpatialGroupTree` for nested
  grids, and `LinearSpatialIndex`.
- `queryWith<Test>` takes the test as a type, so that it is inlined and not a
  virtual call per candidate. Turbo C++ uses abstract classes instead.

To add a method: a constant of `TriangleMeshAccelerationMethod` and its names,
a subclass of `TriangleAccelerationStructure`, and a case in its `create`.

### Invariants

- **Exactness.** Every method gives the hit of brute force bit for bit: the
  same triangle test on the same values, padded boxes, nodes skipped only when
  they are strictly beyond the closest hit, and ties to the lowest index.
- **Read only while tracing.** `SimpleRaytracer::prepareAccelerationStructures`
  builds everything before the first ray, also for `ParallelRaytracer`.
- **Order matters.** A structure that only filters candidates must keep the
  enumeration order of the survivors where ties decide the image.
- `RaytraceStatistics` counts traversals, node visits and entry tests per
  level (`--statistics`) without changing the image.

### Why the BVH is the default

`balls_cowobj.ray` (1280x720, about 5800 triangles) takes 7.7 s with brute
force and 0.45 s with the BVH, on 72 threads of a Xeon Gold 6154. The build
takes 2 ms. On the mesh scenes the grid is within 15 % of the BVH; on the
RenderPark corridor (Galerkin) the BVH is clearly faster. The grid stays as an
alternative and as the reference implementation of [SNYD1987]. It suits well
tessellated surfaces and suffers with objects of very different sizes.

## Limits

- `TriangleMesh::queryFirstHit` and `emitRayCrossings`, used by CSG and by the
  typed queries, are linear loops.
- The scene level is linear by default: see
  [genericRaytracerPlan.md](genericRaytracerPlan.md).
- `SpatialIndex` and `TriangleAccelerationStructure` solve the same problem
  with two interfaces, and `boundingVolumeHierarchy` holds a grid.

## Future work

1. **Traversal for the typed mesh queries.** `queryFirstHit` and
   `emitRayCrossings` report `Indeterminate` triangles, so their traversal must
   visit every leaf whose padded box the ray touches, and not stop at the
   closest hit while an undecided triangle could be nearer. Check: the same
   results as the linear loop over the ray sets of the mesh and CSG tests, and the
   golden images unchanged.
2. **One abstraction.** Make the mesh classes thin adapters over a
   `SpatialIndex` with a triangle test, as `GridTriangleHierarchy` is already.
   Move both packages to one with a neutral name, such as
   `accelerationStructure`, in the four ports and the consumers in one change.
3. **Explicit levels.** Name the bottom level (primitives of one shape) and
   the top level (transformed instances) as Vulkan does, and decide which
   family each one allows.
4. **One query contract for both levels**: closest hit with the tie rule of
   brute force, any hit with an optional candidate filter, a workspace of the
   caller, and counters. The top level uses the bottom one as its exact test.

Items 2 to 4 are accepted when the golden images of the four ports, of
povCpp and of rpkCpp do not change, and the times stay within the noise.

## References

- [WALD2007] Wald, I. "On fast Construction of SAH-based Bounding Volume
  Hierarchies", IEEE Symposium on Interactive Ray Tracing, 2007, pp. 33-40.
- [SNYD1987] Snyder, J., Barr, A. "Ray Tracing Complex Models Containing
  Surface Tessellations", Computer Graphics 21(4), 1987, pp. 119-128.
