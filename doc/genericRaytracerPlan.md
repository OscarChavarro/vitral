# Generic Raytracer Plan: One Geometric Kernel for Vitral, rpkCpp, and povCpp

Date: 2026-12-23
Scope: generalize the raytracing base of Vitral so that different raytracers can be implemented over the same geometric operations, and adapt the three projects of the family to that contract:

- **Vitral** — owns the generic kernel: prepared scene, ray query, hit record, and the simple Whitted raytracer as its first client.
- **rpkCpp** — adapts its raycasters and stochastic raytracers (stochastic raytracing, bidirectional raytracing, photon mapping, simple raycasting) to the Vitral contract.
- **povCpp** — adapts its POV-Ray 1.0 raytracer (solid textures, its own shader pipeline) to the same contract, preserving pixel-identical output.

Out of scope: scene file formats (MGF, POV language), GUI/viewers, and the Galerkin layer, which already moved to Vitral under `render/globalIllumination/galerkin` and becomes one more client of the visibility query.

## 1. Strategy

Vitral is the DNA; rpkCpp and povCpp are proteins. Today each protein carries its own way of asking geometric questions: Vitral's `SimpleRaytracer` iterates bodies, povCpp traverses its baked scene, and rpkCpp queries its `Scene`/`SceneQuery` over RenderPark patches. The genes are already shared — analytic, implicit, mesh, and CSG geometry, BVH and spatial indexes, polygon clipping and triangulation — but the contract between geometry and integrators is not.

The goal is to share the **geometric query kernel**, not to build one universal raytracer. Each integrator keeps its own shading, sampling, and recursion policy; what they share is how a ray interrogates the scene. A simple raytracer must be able to use the kernel without complicating its code: if the simple client gets more complex, the abstraction is wrong. A POV-Ray 1.0 raytracer must keep its particularities — solid textures evaluated in object space, layered materials, its own shader stages, bit-exact arithmetic. A stochastic raytracer must get what sampling needs — BSDF evaluation and sampling with pdf, light sampling, path vertices, multiple importance sampling — as a sampling layer over the same query, without touching the geometry.

## 2. The contract

Three layers, integrators free above them.

### 2.1 Prepared scene (immutable, baked)

An evolution of Vitral's `SimpleSceneSnapshot` and povCpp's baked scene. Building it flattens instancing and hierarchies into tables:

- Instance table: transform, inverse transform, bounds, material binding.
- Primitive table: bounds and precomputed coefficients (quadric coefficients, plane data, triangle edges), so the hot loop never recomputes what does not change between rays.
- Material binding as an **opaque material index**. The kernel does not know `SimpleMaterial`, `PovRayMaterial`, or any BSDF; each integrator resolves its own material from its own table through the index.
- Acceleration structure over the tables (BVH with binned SAH, voxel grid, or brute force as reference), chosen by configuration, with identical answers for every choice.

This requires one surgery in the current code: Vitral's `RayHit` carries `SimpleMaterial*`, `Image*`, and `NormalMap*`, so the geometric kernel knows the simple raytracer's material model. Those pointers leave the hit record and are replaced by the opaque material index.

### 2.2 Ray query

One query object over the prepared scene, with a per-thread workspace and ray statistics, offering exactly three operations:

- **Closest hit** — camera and secondary rays.
- **Any hit** — shadow rays and visibility, with early exit.
- **All crossings** — CSG evaluation, refraction, and media, where entering/exiting and ordered crossings matter. Vitral's existing crossing machinery is the base; integrators that do not need crossings do not pay for them.

The hit record carries: distance, hit point, geometric normal, shading normal and tangent, texture coordinates, **object-space point** (required by POV-Ray solid textures, which evaluate pigment in 3D), instance/primitive/face identity, front/back facing, and the opaque material index. A detail mask lets a shadow ray skip normals and texture coordinates it will never read.

The epsilon and self-intersection policy is a **parameter of the integrator**, not of the kernel. POV-Ray compatibility needs its exact arithmetic to keep absolute error zero on its 108 scenes; a path tracer needs stochastic offsets. A kernel that imposes its own epsilon cannot serve both.

### 2.3 Integrators as clients

- **Whitted (Vitral simple raytracer)**: closest hit, shadow any-hit, reflection/refraction recursion, the existing shader composition with indirect-illumination providers. It must stay simple; it is the canary of the abstraction.
- **POV-Ray 1.0 (povCpp)**: its shader pipeline, solid textures, layered materials, fog, and compatibility arithmetic stay in povCpp as a front end over the common query. Its baked scene is assimilated as the prepared-scene primitive format where the two coincide.
- **Stochastic (rpkCpp)**: path tracing, bidirectional path tracing, and photon mapping add a sampling layer — BSDF evaluate/sample/pdf, direct-light sampling, path vertex records, MIS weights — over the same query. Their scene knowledge (RenderPark patches, MGF) stays in rpkCpp as an adapter that builds the prepared scene.
- **Raycasting**: closest hit without recursion; the degenerate client that proves the kernel has no hidden Whitted assumptions.
- **Galerkin**: visibility through the same query, replacing its current scene adapter over time.

## 3. Baseline

Before any change, measure the baseline **in the C++ port only**, for the raytracers of the three projects, **using only the parallel versions**:

- Vitral simple raytracer, parallel version, on its reference scenes (MIT corpus).
- povCpp renderer, parallel version, on the 108 original POV-Ray 1 scenes.
- rpkCpp raycasters and stochastic raytracers, parallel versions, on their test corpus, soda scene included.

Baseline record per raytracer: wall-clock time (mean or median of repeated runs, stated), thread count, scene, build flags, and the golden images that define correctness. Strict IEEE floating-point behavior is part of the contract: no fast-math, in baseline or in any later measurement.

The baseline also profiles where time goes — traversal, intersection, shading/sampling — so that the dispatch question of section 5 is decided with numbers, not taste. Intersection cost dominates for analytic quadrics and CSG, where dispatch is noise; for triangles the test is cheap and dispatch plus pointer chasing can be half the cost. The profile says which regime each project lives in.

## 4. Phases

All design work happens first in the **C++ port**. Other ports migrate only after the C++ result is proven, following the same protocol as the Galerkin plan.

### Phase 0 — Baseline (C++)

Freeze golden images and performance numbers per section 3. Record coupling metrics: places where each raytracer bypasses or duplicates geometric operations that the kernel should own.

### Phase 1 — Kernel extraction in Vitral (C++)

- Extract the prepared scene and the ray query from `SimpleRaytracer`; remove material/texture pointers from the hit record in favor of the opaque material index; add object-space point and front/back facing to the hit record.
- `SimpleRaytracer` becomes a client of the kernel. Its golden images do not change by one pixel, and its code does not grow in complexity; ideally it shrinks.

### Phase 2 — povCpp on the contract (C++)

- povCpp builds the prepared scene from its POV scene and traces through the common query, keeping its shader pipeline, solid textures, and compatibility arithmetic.
- Gate: absolute error zero on all 108 scenes, exactly as today. Any pixel difference stops the phase.
- Assimilate povCpp's baked-scene coefficient precomputation into the prepared-scene format where it generalizes.

### Phase 3 — rpkCpp raycasters on the contract (C++)

- The simple raycasters and the stochastic raytracers build the prepared scene from the RenderPark scene through an adapter in rpkCpp, and trace through the common query.
- The sampling layer (BSDF, light sampling, path vertices, MIS) is defined in Vitral over the query, with rpkCpp's implementations as the reference behavior.
- Gate: rpkCpp golden images unchanged, soda included.

### Phase 4 — Dispatch tournament: five branches

With the contract working in all three projects, create **five branches** in the projects, one per dispatch strategy for the geometric hot loop. Each branch implements the same contract with a different dispatch mechanism:

1. **`dispatch/two-level`** — Generic BVH traversal; each leaf holds a homogeneous run of primitives of one type. The type switch executes once per leaf; inside, a tight loop with the intersector inlined over a contiguous array. Dispatch cost is amortized over the leaf, and the branch predictor always hits.
2. **`dispatch/soa-tables`** — Structure-of-arrays tables per primitive type: centers in one array, radii in another, coefficients in another. The inner loop reads sequential memory and the compiler can vectorize. Same flat-table pattern already used by the Galerkin layer, and the natural model for the future Rust port.
3. **`dispatch/cheap-only`** — Polymorphism only where it is cheap: material and shader dispatch once per hit, never per primitive; the geometric loop uses tables and switches. This branch is the control that measures how much of the cost is dispatch placement rather than data layout.
4. **`dispatch/csg-bytecode`** — CSG trees flattened into a postfix bytecode array (operands and operations as integers in a table), so crossing evaluation is a switch loop over contiguous memory with no pointers, combined with the best simple strategy for the non-CSG primitives.
5. **`dispatch/scene-monomorphization`** — The query is specialized for the primitive types actually present in the prepared scene, generating traversal code with only those intersectors: templates in C++, generated code from the same specification in the other ports. The protein expresses only the genes it uses — the ribosome philosophy applied to the hot loop — at the highest risk of cross-port divergence.

Every branch must, before it can be compared:

- Compile with **zero errors and zero warnings** in the three projects.
- Pass the full test suites **in parallel**, respecting the golden images: Vitral MIT corpus unchanged, povCpp absolute error zero on 108 scenes, rpkCpp corpus unchanged with soda included.
- Be measured for performance against the section 3 baseline, same scenes, same thread counts, same build flags, parallel versions only.

### Phase 5 — Comparison, merge, and branch preservation

- Compare the five branches on measured performance per project and per scene, correctness (all must be exact; a faster branch that changes a pixel is disqualified, not penalized), code complexity, and cross-port parity risk.
- **Only the branch with the best measured result is merged to `main`.**
- The other four branches are **kept, not deleted**, for later analysis and for the Vulkan work of section 6: a strategy that loses on CPU may win on GPU, and the branches are the experimental record.

### Phase 6 — Port migration

After the merge, migrate the winning design to Java, TypeScript, and Turbo C++, in that order, with the established gates: zero errors and warnings; parallel tests with 72 threads including soda in C++ and Java; 24 threads without soda in TypeScript; serial only without soda in Turbo C++; golden images respected in every port.

## 5. Why dispatch is the risk, and what the baked scene buys

A virtual call itself costs a few nanoseconds. What costs is what it prevents: inlining the intersector, branch prediction when primitive types are mixed, and cache locality when every primitive is a pointer into a scattered object graph.

The baked prepared scene helps in three ways, none of which is dispatch by itself: it **precomputes** (coefficients, inverse transforms, bounds), it **flattens** (instances, hierarchies, and CSG become contiguous tables, no pointer graph), and it **orders** (primitives grouped by type and material at build time). Ordering is the decisive one: it is what turns per-primitive dispatch into per-block dispatch, and it is what makes branches 1, 2, and 5 possible at all.

## 6. Design parameter: Vulkan compute raytracers

At the end of this process, a **Vulkan version with compute shaders** will implement compatible raytracers over the same contract. This is a design parameter from the start, not an afterthought:

- The prepared scene must be uploadable to the GPU as flat buffers: tables of instances, primitives, and materials, with no pointers and no object graph. Designs that require pointer chasing on the CPU will require a second scene representation on the GPU, and that duplication is a cost counted against them.
- The ray query must be expressible as a compute-shader traversal over those buffers: BVH nodes as a flat array, primitive dispatch as a switch over a type tag, hit record as a fixed-size struct. Strategies that map directly — SoA tables, type-tagged homogeneous runs, CSG bytecode — **gain points** in the Phase 5 comparison, explicitly and in writing, even when their CPU numbers are not the best.
- The hit record and the material index are the CPU/GPU boundary: the same record layout should serve a CPU integrator and a compute-shader integrator, so that Whitted, POV-Ray, and stochastic integrators can each have CPU and GPU expressions of the same protein.
- The five branches are preserved after the merge precisely so the Vulkan implementation can re-run the tournament on GPU terms, reusing whichever branch's data layout the compute shaders prefer, instead of starting the design from zero.

## 7. Gates and progress reporting

Every phase passes all gates before the next starts, scoped to the port under work (C++ in Phases 0–5; each port in its turn in Phase 6):

- **Build gate**: zero errors, zero warnings.
- **Test gate**: full suites in parallel, golden images respected — Vitral MIT corpus, povCpp AE = 0 on 108 scenes, rpkCpp corpus with soda where it applies (72 threads C++/Java with soda; 24 threads TypeScript without soda; serial Turbo C++ without soda).
- **Performance gate**: before/after table per phase against the baseline, parallel versions only; a regression beyond measurement noise is explained and accepted explicitly, or fixed, before the phase closes. In Phase 4, the table compares all five branches side by side.
- **Progress report**: at the end of each phase, a progress table of the whole plan with colored emojis — 🟢 finished, 🟡 in progress, 🔴 pending, ⚪ not applicable — followed by gate results, the performance table, and decisions or new flags for the steering committee.

Example report format:

| Phase | Content | Vitral | rpkCpp | povCpp |
|---|---|---|---|---|
| 0 | Baseline (C++, parallel) | 🟢 | 🟢 | 🟢 |
| 1 | Kernel extraction in Vitral | 🟡 | 🔴 | 🔴 |
| 2 | povCpp on the contract | ⚪ | ⚪ | 🔴 |
| 3 | rpkCpp raycasters on the contract | ⚪ | 🔴 | ⚪ |
| 4 | Five dispatch branches | 🔴 | 🔴 | 🔴 |
| 5 | Comparison and merge of the winner | 🔴 | 🔴 | 🔴 |
| 6 | Port migration | 🔴 | 🔴 | 🔴 |

## 8. Acceptance criteria

- One geometric kernel in Vitral — prepared scene, ray query, hit record with opaque material index — used by the Whitted simple raytracer, the POV-Ray 1.0 raytracer with solid textures and its own shaders, the stochastic raytracers, simple raycasting, and Galerkin visibility.
- The simple raytracer is not more complex than before; povCpp keeps absolute error zero; rpkCpp golden images are unchanged.
- Five dispatch branches were built, all correct, all measured against the C++ parallel baseline; only the best measured result merged to `main`; the other four remain available for analysis and for the Vulkan compute implementation.
- The winning data layout is uploadable to Vulkan compute shaders as flat buffers, and the branch comparison records, in writing, how each strategy scored on GPU affinity.
- Cross-port parity holds after migration, with golden images respected in every port.

Resistance is futile: every raytracer that approaches will be adapted to serve Vitral — each keeping its own shading, its own sampling, and its golden images, pixel by pixel.
