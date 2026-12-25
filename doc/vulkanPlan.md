# Vulkan 1.4 Integration Plan for Vitral (C++ Port)

Date: 2026-12-25
Source material: `simpleRaytracer` (Whitted raytracer over OBJ/MTL scenes, Vulkan 1.4,
two GPU backends, parametric compute mode, plus the `CrtSimulator` raster/compute user).
Target: the Vitral C++ port. Java, TypeScript and Turbo C++ get **no** Vulkan port.
Platforms: Linux, Windows, and macOS via MoltenVK. A native Metal layer for macOS
comes later, reusing the same contracts defined here.

## 1. What the source project already gives us

The attached project is not a sketch; it is a staging copy of the future module,
written in Vitral style (C++11, `java::` containers, no STL, one class per file,
`__VULKAN_...__` header guards, explicit ownership):

- `vulkan14/` — `vitral_vulkan14`, a generic Vulkan support library that knows
  nothing about scenes, materials or cameras. Packages: `context` (instance,
  device selection, portability subset for MoltenVK), `debug`, `memory`
  (resource allocator, low-level device memory allocator with range allocator,
  staging copies), `resource`, `buffer` (sub-allocation), `image` (offscreen
  targets, readback to `RGBImageUncompressed`), `samplers`, `command`,
  `descriptorSets` (including push descriptors, core in Vulkan 1.4), `shader`
  (SPIR-V loading), `pipeline` (graphics pipelines, dynamic rendering,
  fullscreen pass), `dynamicRendering`, `swapChain`, and the ray-tracing
  packages `bottomLevelAccelerationStructure`, `topLevelAccelerationStructure`,
  `rayTracing` (KHR pipeline + shader binding table) and `computeRayTracing`
  (software two-level BVH over Vitral's `BinnedSahHierarchy`, flattened to
  `std430` storage buffers, traversed in compute shaders; core Vulkan 1.4 only,
  so it runs on Pascal-class GPUs and MoltenVK).
- Two GPU backends chosen at runtime: hardware ray tracing (`rtx`,
  `VK_KHR_ray_tracing_pipeline`) and compute (`gpu-compute`), plus `auto`.
- A parametric mode that is the seed of the geometry work: spheres and an
  infinite plane traced as canonical analytic surfaces in compute shaders
  (`sphere.glsl`, `infinitePlane.glsl`, placed by instance transform as a
  `SimpleBody`), with a wavefront tracer over work queues
  (`vkCmdDispatchIndirect`): ray generation, closest hits, shading, shadow rays.
- `etc/vulkanShaders/` — shader sources: ray-tracing shaders, compute shaders,
  traditional graphics shaders, shared scene types.
- `testsuite/vulkan14/WhittedRaytracer` (thin application, offline mode,
  interactive mode with Vitral camera controller) and `CrtSimulator` (second,
  unrelated user of the library: Appel hidden line on a simulated CRT), which
  proves the library is generic.
- Vitral is consumed as an external checkout (`VITRAL_HOME`), not copied.

Integration therefore means: move the library into Vitral, promote the
parametric geometry shaders to a complete geometry layer, and wire the result
into `SceneEditorApplication` and `RendererConfiguration` — not rewrite it.

## 2. Target layout in Vitral

```
vitral/
  cpp/
    base/            (unchanged; no Vulkan dependency ever enters base)
    opengl1/         (existing)
    opengl4/         (existing)
    vulkan14/        NEW library, sibling of opengl1/opengl4
      CMakeLists.txt
      README.md
      src/main/vsdk/toolkit/render/vulkan14/   (packages as in the source)
      src/test/...                              (unit tests)
    testsuite/
      ApplicationCases/SceneEditorApplication/  (gains a Vulkan mode)
      .../VulkanWhittedRaytracer/               (the source app, as example)
      .../CrtSimulator/                         (optional; second library user)
  etc/
    vulkanShaders/    NEW shader folder, sibling of the existing shader folders
      common/         shared types, ray/hit records, math
      geometry/       one .glsl module per Vitral geometry (section 4)
      computeShaders/ wavefront kernels: raygen, intersect, shade, shadow
      rayTracingShaders/  KHR pipeline shaders (rtx backend)
      traditionalGraphicsShaders/ fullscreen/post passes
      integrators/
        simpleRaytracer/   Whitted shading for the simple raytracer
        (later) povRay/    povCpp's own shaders, reusing geometry/
        (later) renderPark/ rpkCpp's own shaders, reusing geometry/
```

Rules:

- `cpp/vulkan14` depends on `vitral_base` and the Vulkan SDK only. Windowing
  (GLFW/X11/Win32/Cocoa) is needed only to create the `VkSurfaceKHR` handed to
  the swap chain, exactly as in the source. `base` never includes a Vulkan
  header; the dependency arrow points one way, as with `opengl4`.
- The library builds only on Linux, Windows and macOS (MoltenVK). CMake must
  detect the Vulkan SDK and skip the module cleanly (with a clear message, not
  an error) when it is absent, so the rest of the C++ port still builds
  everywhere. No Vulkan code, headers or build steps appear in the Java,
  TypeScript or Turbo C++ ports.
- Shaders live as sources under `etc/vulkanShaders/` and are compiled to SPIR-V
  at build time (glslang, target `vulkan1.4`), into the build tree's `etc/spir-v`
  mirror, as the source project does. No precompiled SPIR-V is committed.
- Style is Vitral style, as the source already follows. Ownership in new code
  follows the ownership scheme of `rustPreparationPlan.md` (OWN / ARENA /
  SHARED / BORROW / SCRATCH): GPU resources are OWN values with deterministic
  destruction order; the prepared scene uploaded to the GPU is an immutable
  SHARED value; per-frame workspaces are SCRATCH.

## 3. The contract: geometry compute shaders as a reusable layer

The decisive design point, for povCpp and rpkCpp later: **geometry intersection
and CSG classification are a shared shader library; shading/integration is
per-raytracer.**

- `etc/vulkanShaders/geometry/` contains one GLSL module per Vitral geometry,
  with the same name, local coordinates and algorithm as the C++ class
  (`sphere.glsl` ↔ `Sphere`, as the source already does for `Sphere` and
  `InfinitePlane`). Each module exposes, over a flat numeric record (the GPU
  image of the CPU `PreparedScene` row):
  - `intersectClosest(record, ray, inout hit)` — closest-hit query;
  - `intersectAny(record, ray, tMax)` — shadow/any-hit query;
  - `collectCrossings(record, ray, inout crossings)` — all boundary crossings,
    ordered, for CSG;
  - `classify(record, point)` — inside / outside / on-boundary, for CSG
    classification and media.
  These are the GPU counterparts of the three CPU questions of
  `SceneRayQuery` (closest hit, any hit, all crossings) plus containment.
- The hit record is the fixed-size GPU counterpart of `RayHit`: distance,
  point, geometric and shading normals, tangent, uv, object-space point (for
  solid textures), instance/primitive/face identity, front/back flag, and the
  opaque material index. Geometry modules never see materials; each integrator
  resolves the material index in its own table, exactly as on CPU.
- Epsilon and self-intersection policy belong to the integrator, passed as
  parameters (minimum t, exclusions), never baked into geometry modules.
- Dispatch on GPU is a type-tag `switch` over homogeneous runs of the prepared
  scene — the same two-level dispatch the CPU kernel uses — so one intersection
  kernel serves every integrator. CSG is evaluated from crossings with the
  membership code, mirroring `CsgMembershipCode` on CPU.
- Integrators (simple Whitted now; POV-Ray and RenderPark later) provide their
  own ray-generation, shading and sampling shaders under
  `etc/vulkanShaders/integrators/<name>/` and link the geometry modules
  unchanged. If a geometry module ever needs an integrator-specific change,
  that is a contract defect to fix in the module interface, not a fork.

## 4. Geometry coverage

Every Vitral geometry gets a GPU module, in this order (analytic first, because
they are the ones a mesh cannot replace):

1. Already present in the source: `Sphere`, `InfinitePlane`, triangle meshes
   (hardware BLAS and compute BVH paths).
2. Analytic volumes: `Box`, `Cone`, `Tube` (cylinder), `Torus`, `Prism`,
   `HalfSpace` / `PlanarHalfSpace`, `QuadricSurface` (with
   `QuadricCoefficients`), `ImplicitSolid`, `PolynomialSurface`, `BlobSolid`,
   `HeightFieldSolid`, `VoxelVolume`.
3. Surfaces: `Triangle`, `PlanarFace` (with its parametrization),
   `PolygonMesh`, `QuadMesh`, `TriangleMesh`/`TriangleStripMesh`,
   `ParametricBiCubicPatch` (subdivision or direct intersection, matching the
   CPU algorithm), `ExtrusionSurface`, `ElevationGridSurface`,
   `FunctionalExplicitSurface`, `Md2Mesh`, `Arrow`.
4. `PolyhedralBoundedSolid`: traced through its faces (`PlanarFaceTable` is
   already a flat table); classification via crossings parity / winding as on
   CPU. This is also the fallback representation of section 5.
5. CSG: union/intersection/difference over any of the above via crossings +
   membership code; nested CSG via instance paths, mirroring
   `RayInstancePath`.

Each geometry lands with: the GLSL module, the CPU-side record packing (from
the prepared scene), and a differential test (section 7) proving GPU and CPU
agree on hits and classification for a ray corpus over that geometry.

## 5. Polygonal fallback via RendererConfiguration

For primitives that can export themselves to `PolyhedralBoundedSolid`, the user
may choose a polygonal approximation instead of the analytic GPU intersection:

- New option in `RendererConfiguration` (base, so all renderers can read it;
  only the Vulkan renderer acts on it for now):
  `usePolygonalApproximationOnGpu` (name to confirm against existing
  configuration naming), **default off**. Analytic is the default; polygonal is
  an explicit user choice.
- When on, such primitives are tessellated through their existing
  `PolyhedralBoundedSolid` export at scene-preparation time and traced as
  faces; when off, they use their analytic geometry module. Primitives without
  an export always use their module; primitives without a module yet use the
  polygonal path and report that in the log until their module lands.
- The option is exposed in `SceneEditorApplication`'s renderer configuration UI
  next to the existing renderer choices, and is part of the saved configuration
  like the other options.

## 6. SceneEditorApplication Vulkan mode

- A new renderer choice, "Vulkan 1.4", alongside the existing CPU parallel
  raytracer and OpenGL modes. Selecting it renders the current scene with the
  GPU Whitted integrator (simple raytracer shading, indirect-illumination
  providers as supported), with the same camera controller, interaction and
  progressive behavior the CPU parallel raytracer gives the user.
- Backend selection `rtx | gpu-compute | auto` (from the source) is a renderer
  option; `auto` prefers hardware ray tracing and falls back to compute, which
  is what makes macOS/MoltenVK and older GPUs work. If no Vulkan 1.4 device is
  present, the mode is disabled in the UI with the reason shown; the
  application never fails to start because of Vulkan.
- Scene edits rebuild or refit the prepared scene and acceleration structures
  incrementally where the source already supports it (TLAS refit, instance
  updates); full rebuild is the correct fallback.
- Offline rendering from the editor (save image) uses the same GPU path with
  readback, so editor, offline example and tests share one implementation.

## 7. Verification

The gate for every phase is concrete and non-negotiable:

1. **Compiles with zero errors and zero warnings** (C++ port, `cpp/vulkan14`
   included; on a machine without the Vulkan SDK the module is skipped cleanly
   and the rest still compiles warning-free).
2. **Runs the MIT scenes**: every scene in `etc/geometry/mitscenes/` renders
   with the Vitral simple raytracer on Vulkan, through the example program
   included in the testsuite (the moved Whitted application, extended to load
   the `.ray` MIT scenes, not only OBJ). A scene that cannot run yet is listed
   by name with the missing geometry/feature; the list only shrinks.
3. **Exports an image and measures similarity against the CPU reference**: for
   each MIT scene, the Vulkan render is exported to an image file (PNG, via the
   existing readback to `RGBImageUncompressed`), and compared against the image
   rendered by `RaytracingOfflineExample` in the C++ testsuite
   (`cpp/testsuite/OfflineExamples/RaytracingOfflineExample`, whose
   `goldenImages/` already hold the CPU reference renders and
   `checkGoldenImages.sh` the comparison harness to extend).

Similarity metric (GPU float arithmetic is not bit-identical to CPU, so exact
equality is the wrong gate; an unmeasured "looks the same" is worse):

- Per scene, report: **maximum absolute per-channel difference**, **mean
  absolute error**, **RMSE / PSNR**, and the **fraction of pixels** whose
  difference exceeds 1/255 and 8/255 in any channel.
- A scene passes when PSNR and the outlier-pixel fractions are within the
  thresholds recorded for that scene in the test data. Thresholds are set from
  the first correct implementation, reviewed once by a human looking at the
  diff image, and then frozen: loosening a threshold requires the same review
  and a written reason, never a silent edit to make a run green.
- The test exports, per scene: the Vulkan image, the CPU reference image, and
  a diff image (amplified), so a failure is inspectable, not just a number.
- Analytic mode is compared against the CPU analytic render; the polygonal
  approximation mode (section 5) is compared separately, with its own
  thresholds, because tessellation differences are expected and must not mask
  analytic regressions.
- Both backends (`rtx` and `gpu-compute`) run the same scenes and metric; on
  macOS the corpus passes through MoltenVK (compute path at minimum).
- **Differential geometry tests**: per geometry, a corpus of rays (including
  grazing, tangent, inside-origin and CSG-boundary cases) where GPU closest
  hit, any hit, crossings and classification are compared against the CPU
  kernel. This is the contract test that povCpp/rpkCpp will rely on.
- **Performance**: measured and tabulated against the CPU parallel raytracer
  (72 threads) per MIT scene, including scene-preparation/upload time
  separately from trace time. No performance claim without the table.
- **Progress report** at each phase end: table with 🟢/🟡/🔴, gate results
  (warnings, scenes running, similarity table), performance table.

## 8. Phases

### Phase 0 — Baseline
Record the `RaytracingOfflineExample` reference images and CPU timings for
the `etc/geometry/mitscenes/` corpus; inventory the source
project (library, shaders, both applications) and freeze what moves unchanged.

### Phase 1 — Library move
Move `vulkan14/` to `cpp/vulkan14` as a sibling of `opengl1`/`opengl4`, shaders
to `etc/vulkanShaders/`, Whitted application to the testsuite as an example.
CMake: optional module, Linux/Windows/macOS(MoltenVK) only, clean skip without
SDK. The example must render its scenes exactly as before the move.

### Phase 2 — Prepared-scene bridge
Upload Vitral's CPU `PreparedScene` (flat numeric rows, type tags, opaque
material indices) to GPU buffers; one intersection kernel dispatching by type
tag over homogeneous runs. Triangle meshes and the two existing analytic
geometries run through this bridge; the OBJ-only path of the source becomes a
special case, not the model.

### Phase 3 — Geometry modules
Section 4, in order, each with its differential test. CSG crossings and
classification land with the first two analytic volumes, not at the end.

### Phase 4 — Simple raytracer integrator on GPU
Whitted shading with Vitral materials, textures, bump, shadows, reflection/
refraction and the indirect-illumination providers, as integrator shaders over
the geometry layer. Golden-image parity with the CPU simple raytracer.

### Phase 5 — SceneEditorApplication mode + RendererConfiguration option
Section 5 and 6: Vulkan mode in the editor, backend choice, polygonal fallback
option (default off), graceful absence of Vulkan.

### Phase 6 — Hardening and measurement
Full corpus on both backends and MoltenVK; performance table vs CPU parallel;
documentation: how the module was built from the source project and the
bibliographic references, replacing plan documents with that summary.

### Later (separate plans)
- povCpp and rpkCpp GPU integrators: their own shading/sampling shaders over
  the same geometry modules; stochastic/path/bidirectional and POV solid
  textures on GPU.
- Native Metal layer for macOS, reusing the geometry contract and record
  layouts; only the API layer changes.
- Rust port of the CPU side proceeds in parallel (`rustPreparationPlan.md`);
  the flat prepared-scene records defined here are the shared boundary.

## 9. Acceptance criteria

- `cpp/vulkan14` builds as a sibling library on Linux, Windows and
  macOS/MoltenVK, and is cleanly absent elsewhere; other ports untouched.
- Every Vitral geometry has a GPU module (intersection + CSG classification)
  with a passing differential test against the CPU kernel.
- `SceneEditorApplication` offers a Vulkan mode behaving like the CPU parallel
  raytracer, with `rtx`/`gpu-compute`/`auto` backends and graceful fallback.
- `RendererConfiguration` exposes the polygonal-approximation option, default
  off, honored by the Vulkan renderer.
- Every MIT scene in `etc/geometry/mitscenes/` renders on Vulkan through the
  example program, exports an image, and passes the similarity metric against
  the `RaytracingOfflineExample` CPU reference on both backends; compilation
  is warning-free; performance is measured and tabulated against the CPU
  parallel raytracer.
- The geometry shader layer is integrator-agnostic, ready for povCpp and
  rpkCpp to reuse with their own shaders.

| Phase | Content | C++ |
|---|---|---|
| 0 | Baseline | 🟢 |
| 1 | Library move | 🟡 done and tested on Linux; the Windows and macOS (MoltenVK) builds have not been tried |
| 2 | Prepared-scene bridge | 🟢 |
| 3 | Geometry modules | 🟢 except subclasses of `ImplicitSolid` written in C++, which have no shader |
| 4 | Simple raytracer integrator | 🟢 |
| 5 | SceneEditor mode + configuration | 🟢 Xt variants (`xm`, `xaw`, with OpenGL 1 and 4); GTK 4 has no 2D canvas to present it |
| 6 | Hardening and measurement | 🟡 the similarity limits need the review of a person; MoltenVK not tested |

The result is described in [vulkan.md](vulkan.md).
