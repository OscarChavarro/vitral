# Hidden line rendering

Vitral draws polyhedral solids as projected 2D lines without a depth buffer, with
the algorithm of quantitative invisibility of [APPE1967]: visible contour lines,
other visible lines and hidden lines come out as three sets. The renderer is
complete in the four ports; Java, C++ and TypeScript also have a parallel version
with the same results. Turbo C++ is serial by design. What is pending is speed:
fewer visibility queries per edge, and cheaper frames in TypeScript.

## What exists

| Part | Where (from `<port>/base/src/main/vsdk/toolkit/`) |
|---|---|
| Serial renderer | `render/hiddenLine/HiddenLineRenderer` |
| Parallel renderer | `render/hiddenLine/ParallelHiddenLineRenderer`, `ParallelHiddenLineTimings` (Java, C++, TypeScript) |
| Worker side (TypeScript) | `ParallelHiddenLineBlockRenderer`, `ParallelHiddenLineTransfer`, `PolyhedralBoundedSolidTransfer`; Node workers in `typescript/fs`, web workers in each application |
| Visibility of a point | `environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidPredicates` |
| Caches of the queries | `PolyhedralBoundedSolid.beginVisibilityQueries` / `endVisibilityQueries` |

Users: the projected lines views of the scene editor (`ProjectedLinesViewBuilder`),
`PolyhedralBoundedSolidExample`, and in C++ also Sketchpad and `CrtSimulator`.

### Algorithm

1. Prepare a *generation*: the ordered cache of edges, the cache of contour edges and
   the query caches of each solid. An edge is a contour when one of its faces looks at
   the camera and the other does not. The orientation of a face is that of its Newell
   plane, never that of its first three vertices, which is wrong at a reflex corner.
2. Split each edge at every contour that crosses its image. Crossings closer than
   `VSDK.EPSILON` become one.
3. Classify each piece by the quantitative invisibility of its midpoint against the
   whole scene: 0 is visible.
4. Project the pieces and append them to the three output buffers.

Free lines (curves, grids, meshes) are hidden by the solids and hide nothing.

### Contracts

- **Quantitative invisibility** is the number of times the straight line of sight enters
  the interior of the solid. The line is cut at every crossing with a face, and the
  midpoint of each interval is inside, outside or on the surface; only entries into the
  inside count. A tangent or coplanar line of sight counts 0. Do not move the line of
  sight or the point to avoid a degenerate case: any fixed displacement grazes another
  face in other orientations.
- **The solids must not be edited while a rendering runs**, nor the bodies and the
  camera. `isQueryingSolid` tells if a solid is in use. Renderings that share a solid
  wait for each other. In TypeScript the workers have copies, and a call renders the
  solids as they were when it began.
- The query caches keep one plane and one box per face. They are released when the
  rendering ends, also after a failure.
- `debugEdgeIndex` logs the splits of one edge.

### Parallel version

Edges are independent once the generation is prepared, so the ordered edge cache is cut
in contiguous blocks, not the scene: one large solid uses all the threads. Threads take
the next pending block, each block writes in its own buffers, and the caller appends the
blocks in order. Lines, order, values and diagnostics are those of the serial renderer
for any number of threads, block size and scheduling order.

- Scenes with a body that is not a `PolyhedralBoundedSolid`, and scenes of less than two
  blocks, run on the thread of the caller.
- If a block fails, the pending ones stop, the call waits for the running ones, releases
  the caches and throws `IllegalStateException`. The buffers of the caller stay as they were.
- The threads are the ones of the parallel streams (`IntStream`), which all the parallel
  code shares. TypeScript has workers of its own, that `dispose` stops.
- By default there is one thread per processor and 8 blocks per thread, with a minimum size:

| Port | Edges per block, at least | Threads |
|---|---:|---|
| Java | 16 | `IntStream.range(0, n).parallel()`; the call blocks |
| C++ | 16 | `java::IntStream`, the same, over POSIX threads; without them, the thread of the caller |
| TypeScript | 128 | Workers given by a factory; the call answers a promise, and free lines are one more task |

Measured on 72 processors (Kurlander bowl, 3396 edges; sphere, 4032 edges). In Java and
C++, 16 edges beat 32 by 17 to 20% on the bowl, and with 4 the merge costs more than it
saves. In TypeScript each worker rebuilds the solids, prepares the generation of each frame
and compiles the code again: 128 edges beat 32 by 16 to 29% and halve the peak memory
(4.6 GB against 8.7 GB).

| Kurlander bowl, warm | Serial | 72 threads |
|---|---:|---:|
| C++ | 455 ms | 34 ms |
| Java | 581 ms | 42 ms |
| TypeScript, Node workers | 4630 ms | 490 to 570 ms |

### Tests

- `HiddenLineRendererTest`: visibility and splits against oracles that do not use the
  kernel (rays, dense sampling), in many orientations.
- `PredicatesQiScanTest`, `PolyhedralBoundedSolidPredicatesTest`: queries against the
  boxes that make the object of [APPE1967]. A sampled ray cannot decide a tangent, so only
  clear depths count: over 5e-3 it must be hidden, under 5e-5 visible.
- `ParallelHiddenLineRendererTest`: equality with the serial renderer, shared solids,
  failures, interruption and disposal.

To inspect one frame without a window, run `PolyhedralBoundedSolidExample` with `--offline`,
`--edge-index -3` and `--appel-dump <file>`: the JSON file has the type of each edge and
the invisibility of each piece.

## Limits

- One visibility query per piece of edge; each query looks at every face of the solid
  through its box, without a hierarchy.
- In perspective, a face counts as visible when any of its vertices sees its front. A face
  near the silhouette can take the wrong type: this changes the style of a line
  (contour or not), never its visibility.
- The edge segments and the diagnostics have a `deltaQI` that is always 0.
- TypeScript: with a few hundred edges the parallel version is not faster than the serial
  one. More than about 36 workers does not help with the bowl, and each takes about 120 MB.
- Turbo C++ has no test of the hidden line renderer.

## Future work

1. **One query per edge.** Compute the invisibility along the edge as a sum of intervals.
   For each face that looks at the camera and whose box covers part of the image of the edge,
   find the values of `t` where the edge enters or leaves the image of the face and where it
   crosses its plane; the face counts where it covers the edge and is in front of it. Sort the
   ends, and sweep. Check the first interval with one robust query, and use the current method
   for the edge if they disagree.
   - The splits by contours cannot be reused with a sign of +1 or -1 per crossing. Some
     contours cross the image of the edge behind it, and some changes have no contour.
   - It needs a robust sign for 2D orientation, and a parameter of edge against plane with an
     explicit "on the plane" answer, in `PolyhedralBoundedSolidPredicates`.
   - Acceptance: the same invisibility as the midpoint query on every piece, for the object of
     [APPE1967] in 24 x 24 rotations and for the Kurlander bowl; all the tests above; a shorter
     frame of the bowl. Java first.
2. **A hierarchy for the queries**: build a tree over the boxes of the faces in
   `beginVisibilityQueries` (`doc/agents/bvhPlan.md`). Acceptance: identical lines, shorter
   frame of the bowl. It is simpler than 1 and independent of it.
3. **TypeScript frames**: do not prepare the whole generation in each worker when only the
   camera changes, and choose the number of workers from the number of edges. Acceptance: 72
   processors are not slower than 36 with the bowl, and a scene of 550 edges is not slower than
   the serial renderer.
4. **Remove `deltaQI`** from the four ports, with identical
   lines and an updated dump.
5. **Test in Turbo C++**: port `HiddenLineRendererTest`.

## References

- [APPE1967] A. Appel. "The notion of quantitative invisibility and the machine rendering of
  solids". Proceedings of the ACM National Meeting, 1967.
- [FOLE1992] J. Foley, A. van Dam, S. Feiner, J. Hughes. "Computer Graphics: Principles and
  Practice", second edition. Addison-Wesley, 1992. Section 15.3.2.
- [EDEL1990] H. Edelsbrunner, E. Mucke. "Simulation of Simplicity". ACM Transactions on
  Graphics 9(1), 1990.
