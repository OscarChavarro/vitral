# Generic raytracer: one geometric kernel for several raytracers

Vitral owns the way in which a ray asks a scene: a prepared scene, a ray query
and a hit record that know nothing about materials or illumination. The
raytracer of Vitral, the one of povCpp and those of rpkCpp are clients of it,
each with its own shading, sampling and recursion. It exists in the four ports.

## What exists

### Prepared scene

`environment/scene/PreparedScene`, `PreparedSimpleScene` and
`environment/geometry/element/PlanarFaceTable`:

- Flat numeric tables of instances (matrix, inverse, box) and primitives, with
  the coefficients that do not change between rays (`QuadricCoefficients`).
- Primitives are grouped in runs of one type.
- CSG expressions are flattened to a membership code
  (`csg/CsgMembershipCode`).
- An opaque material index per primitive. Each client resolves it in its own
  table; for Vitral, `SurfaceAppearance`.
- An index over the primitives, `SceneIndexMethod`: `BRUTE_FORCE`,
  `WALD2007_BINNED_SAH` or `VOXEL_GRID`, with the same answers.

It is immutable after it is built, so all the threads read it. The Vulkan
renderer uploads its own flat form of the same scene (`VulkanPreparedScene`).

### Ray query

`environment/scene/SceneRayQuery`: closest hit, any hit and all crossings, plus
`closestHitInRanges` and `anyHitInRanges`, which hand whole runs to the test.
Scratch memory is `render/TraceWorkspace`, one per thread.

`RayHit` carries distance, point, normals, tangent, texture coordinates, the
point in object space (for solid textures), the identity of the body and the
primitive, the side, and the material index. A detail mask says what the
caller will read.

**The tolerance belongs to the integrator.** The minimum distance and the
excluded primitives are parameters of the query. povCpp needs its own
arithmetic for identical images; a path tracer needs others.

### Dispatch

Two levels: one switch per run of primitives of the same type, then a tight
loop with the intersector inlined. CSG is evaluated from its code, a loop over
contiguous memory. This was the fastest of the correct alternatives, and it
maps directly to a compute shader. In C++ the class of the test is a template
argument; in the other ports the test is a `PrimitiveRayTest` (one primitive) or
a `PrimitiveRangeRayTest` (a run of them). For Turbo C++ see `turboc/README.md`.

### Clients

| Client | What it adds |
|---|---|
| `SimpleRaytracer`, `ParallelRaytracer` | Whitted recursion and the shaders of Vitral |
| povCpp, `render/bakedScene` | solid textures, layered materials, fog, and the arithmetic of POV-Ray 1.0 |
| rpkCpp, `scene/SceneQuery` | faces of RenderPark, for its raycasters, its stochastic methods and Galerkin visibility |

`render/sampling` has what the stochastic clients share: path vertices,
multiple importance sampling, weighted choice.

### Invariants

- A client that asks for less must not pay for more: a shadow ray does not
  compute normals, and nobody pays for crossings that it does not ask for.
- If a change makes `SimpleRaytracer` more complex, the abstraction is wrong.
- No fast-math: images are compared bit by bit.

## Limits

- **The scene level is linear by default.** `SimpleSceneSnapshot` and
  `SimpleRaytracer` build `PreparedSimpleScene` with its default,
  `BRUTE_FORCE`, in the four ports. Only the tests use the tree and the grid.
- With `VOXEL_GRID`, the transmittance of shadow rays needs a workspace of the
  size of the scene.

## Future work

**Scene index in the raytracer.** Add the choice of `SceneIndexMethod` to
`RendererConfiguration`, beside the one of the meshes, pass it from
`SimpleSceneSnapshot` and `SimpleRaytracer`, and add an option to
`RaytracingOfflineExample` in the four ports. Unbounded bodies stay in a linear
list. Check: `checkGoldenImages.sh` passes with each method, serially and in
parallel; a table of times over the MIT scenes decides the default. Few of
those scenes have many bodies, so the tree may not win in most of them.
