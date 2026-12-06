# CPU parallelization plan for Appel hidden-line rendering

## Objective and scope

Parallelize hidden-line generation in the C++, Java and TypeScript ports for
scenes containing only `PolyhedralBoundedSolid` geometry. Preserve the current
visibility decisions, projected coordinates, line categories and diagnostic
ordering. Turbo C++ remains serial; do not port thread infrastructure or an
asynchronous API to `turboc`.

This document is an implementation plan, not a performance result. Establish
speedup through measurements before enabling automatic parallel execution.
Keep the existing serial entry points available as a reference and fallback.
Other volume conversions, free lines and rasterization are outside the first
parallel implementation; existing calls using them must retain their behavior.

## Current implementation and parallel boundary

The corresponding implementations are:

- `java/base/src/main/vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.java`
- `cpp/base/src/main/vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.cpp`
- `typescript/base/src/main/vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.ts`

They prepare an edge cache and a contour cache, initialize visibility-query
caches, process edges, project classified segments into three calligraphic
buffers, and release the query caches. The scene editor then draws these
buffers through its rendering adapters.

For each edge, the renderer finds contour crossings, sorts and merges their
parameters, and classifies each resulting segment by its midpoint's quantitative
invisibility against the scene. The Java implementation explicitly documents
that incremental propagation of crossing `deltaQI` was abandoned in favor of
the robust midpoint predicate. Preserve this behavior across the three ports.
Do not introduce a different visibility algorithm as part of parallelization.

Edges are independent once preparation is complete. An edge must still query
all potential occluding solids and the complete contour cache. Partition the
edge workload, not the scene's visibility domain. This also allows one large
solid to use multiple cores. The existing `onSequence` bookkeeping must not
introduce a dependency between tasks.

## Execution design

Use the same conceptual stages in all three ports:

1. Validate input and capture a stable render generation: geometry, body
   placement, camera, edge cache, contour cache and query tolerances.
2. Prepare visibility-query caches once per unique solid, before workers start.
3. Assign stable global ordinals to cached edges, independent of body-local
   `edgeIndex` values. Divide the ordered cache into contiguous blocks.
4. Schedule blocks dynamically on a bounded, reusable worker pool. Each block
   processes its edges in order using the existing geometric kernel.
5. Return private block results, indexed by block ordinal. Include separate
   contour-visible, non-contour-visible and hidden segment streams, plus optional
   diagnostics. Never append concurrently to public output buffers.
6. After every task succeeds, merge blocks in ordinal order on the owner thread.
   Preserve existing append semantics for caller-provided buffers.
7. Release query caches and temporary resources only after every worker has
   stopped accessing them. Publish the completed result to the drawing layer.

Use compact segment storage where practical. Do not allocate a default-sized
`Calligraphic2DBuffer` for every individual edge. Bound queued work and temporary
memory; tune block size using measurements rather than fixing one task per edge.
Initially keep sorting and midpoint queries within an edge serial, avoiding
nested pools and changes to numeric evaluation order.

Precompute the camera projection matrix once per generation or worker instead
of reconstructing a projector for every emitted segment. This optimization must
preserve clipping and projection behavior and should be measured separately.

## State and ownership requirements

Audit all methods reachable from contour intersection, midpoint invisibility,
face containment and projection before sharing geometry between native threads.
Reading a scene must not update shared cursors, lazy caches, counters or scratch
objects. `CircularArrayList` in Java documents concurrent read access; verify the
corresponding collections and half-edge navigation in each port independently.

The visibility plane/AABB/tolerance caches currently belong to the solids.
They are not automatically safe for overlapping renders: one render must not
clear another render's caches. For the first implementation, admit only one
active query-cache owner per unique solid, coordinate overlapping requests, and
prevent edits until all readers finish. Deduplicate solids referenced by several
bodies while preserving each body's transform and occlusion contribution.
Never silently fall back to serial execution on the same solid while a parallel
render still owns its caches.

For interactive applications, capture private geometry when edits must continue,
or defer edits through an explicit render/read ownership protocol. A request
generation identifier only prevents stale publication; it does not make mutable
geometry safe. A later improvement may move caches to explicit render-owned
query contexts so overlapping renders can safely share immutable geometry.

Keep scratch rays, intersection records, crossing lists and diagnostics local
to a task. Freeze camera and placement values too. Keep debug settings fixed
for a generation and collect ordered debug records rather than interleaving
worker console output. Reduce any statistics after completion.

On task failure or cancellation, stop scheduling new blocks, cancel pending
work, and wait for running tasks before cleanup. Do not publish partial buffers.
Retain the previous complete image in interactive views and surface failures
through the caller's existing error path.

## Port-specific implementation

### Java

Extract preparation, edge-range processing and ordered assembly from
`HiddenLineRenderer` so serial and parallel paths share the geometric kernel.
Add an instance-owned parallel renderer with a configurable worker count and
explicit shutdown, following the executor lifecycle conventions of
`render/raytracing/ParallelRaytracer.java`.

Use `ExecutorService` tasks and completion/join operations to publish prepared
state safely and establish visibility of worker results. Do not share mutable
output lists. A synchronous parallel API may return after assembly; GUI callers
must run it off the event dispatch thread and publish the result on that thread.
Ensure interruption cannot release caches while workers are still running.

### C++

Follow the existing `java::ExecutorService`, `Callable`, queue and future
abstractions used by `render/raytracing/ParallelRaytracer.cpp`, rather than
introducing a competing threading system. Respect C++11 and the repository's
Java-like container layer; use no `friend` declarations.

Make ownership explicit for query solids, cached edges, block results and task
objects. Use scope-based cleanup where supported, with joins preceding cache
release or geometry destruction on every exit path. Worker callbacks must not
outlive their renderer or render context. Avoid copying owning raw pointers
into independently destructible results.

Provide a synchronous fallback for builds without threading support. Keep the
Turbo C++ source tree and behavior serial. Verify that native kernel consumers
can still build through their existing supported concurrency abstractions;
inspect their local guide before changing kernel-specific integration.

### TypeScript

Promises alone do not distribute CPU work. Use actual browser Web Workers and
Node worker threads through the existing `WorkerExecutor` protocol, injected
worker factories, `BrowserWorkerExecutor` and `NodeWorkerExecutor`. Keep browser
and Node setup outside the platform-neutral geometry kernel.

Add an asynchronous parallel entry point while retaining the synchronous serial
API. Reuse the versioned-scene approach in `ParallelRaytracer.ts`, but define
and validate a BREP-specific transfer format. Inspect
`SimpleSceneSnapshotTransfer` for reusable machinery; do not assume it already
preserves BREP topology.

Encode vertices, ordered faces and loops, half-edge adjacency, stable edge
ordinals, body placements and camera values in a versioned descriptor. Rebuild
the required class instances and topology once per worker per geometry version.
Structured cloning does not retain class prototypes, and JSON alone is not a
topology reconstruction strategy. Prepare each worker's query caches locally.
Separate geometry and camera generations so camera motion need not retransmit
unchanged geometry.

Initially return transferable typed arrays of segment coordinates and category
metadata per block. Keep result buffers private to each worker. Account for
transfer detachment when sending one scene to several workers: copy buffers per
recipient or use a supported shared representation. SharedArrayBuffer is an
optional later optimization; normal message passing must work without it.

Keep pools alive across frames and dispose them explicitly. Reject stale
generations before publication. Test both browser and Node worker startup,
module resolution, failure and cancellation behavior. Use serial execution when
workers are unavailable or the workload is too small to cover transfer costs.

## Delivery sequence

1. Record serial fixtures and timings from the current implementations. Audit
   reader safety and document ownership for caches, geometry and transforms.
2. Extract a shared serial edge-range kernel and ordered result assembly in each
   target port. Demonstrate unchanged serial output before adding concurrency.
3. Implement Java and C++ pools, bounded block scheduling, failure handling and
   deterministic assembly. Preserve the serial entry points.
4. Implement and round-trip-test the TypeScript BREP descriptor, then add browser
   and Node worker adapters and the asynchronous parallel renderer.
5. Integrate complete-result publication in the scene editor and relevant BREP
   examples, including stale-frame rejection and renderer disposal. Retain the
   previous frame while a new generation runs. Preserve serial handling for
   mixed geometry and free-line calls until separately supported.
6. Benchmark and choose workload thresholds and block sizes per platform. Enable
   automatic selection only after correctness and memory criteria pass.

## Validation and acceptance

Compare serial and parallel results within each port with one, two and several
workers, multiple block sizes and deliberately varied completion order. Require
identical line counts, category assignments, stable ordering and diagnostics.
Aim for exact coordinates within a port when arithmetic is unchanged; use
documented numeric tolerances for cross-port comparisons. Compare vector output
before raster images, which can hide duplicate or misclassified segments.

Cover empty scenes, convex solids, concave solids such as `kurlanderBowl`,
multiple mutually occluding bodies, shared geometry with distinct placements,
rotations and nonuniform scales, perspective and orthographic cameras, grazing
views, coincident crossings, degenerate edges, clipping and near-plane cases.
Include one very large solid to prove that parallelism does not depend on body
count. Retain existing hidden-line and quantitative-invisibility regression
suites, including compatibility checks for free lines and other serial calls.

Exercise repeated frames, concurrent requests sharing a solid, attempted edits,
cancellation, worker failure, shutdown and subsequent renders. Verify caches
are neither cleared too early nor leaked. Use the available C++ race and memory
sanitizers and repeated scheduling stress runs for native concurrency.

Measure preparation, worker initialization/transfer, edge processing, merge,
rasterization and total elapsed time separately. Report cold and warm runs,
median and tail latency, worker counts, peak memory and Java garbage collection
effects. Compare serial, parallel with one worker, and increasing worker counts
on small and dense scenes. Include TypeScript's replicated geometry memory.
Set a measured acceptance target for a representative dense scene; do not claim
linear scaling or adopt parallel defaults based only on kernel timings.

The change is complete when all three target ports pass serial equivalence and
lifecycle checks, show a measured benefit on substantial workloads, retain a
usable serial fallback, and Turbo C++ still uses its existing serial renderer.
Any deployment to test machines must follow `doc/portability.md` when requested.
