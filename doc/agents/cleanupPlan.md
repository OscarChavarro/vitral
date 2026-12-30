# Cleanup plan

Plan to solve the defects, rule deviations and technical debt of
[knownBugs.md](../knownBugs.md). None of the stages below is done. When an entry is
solved, delete it from that file, and delete the step from this plan.

## Rules for every stage

- **Java first, then the ports.** Change and verify `java/`, then port
  literally to `cpp/`, `turboc/` and `typescript/`, with the same names (see
  [attributesGettersAndSettersNames.md](../attributesGettersAndSettersNames.md)).
  Entries that are only in some ports are solved there, to match Java.
- **Behavior does not change unless the stage says so.** Stage A changes what
  happens on errors, stage F the last digits of results, and stage K wrong
  results. In the others the
  outputs of the offline examples stay byte for byte the same.
- **Check of each stage**: the tests of each port
  (`<port>/scripts/compile.sh`, `turboc/scripts/runTests.sh`), the offline
  examples against their reference outputs, `scripts/checkAttributeNames.py
  --all`, `scripts/ownershipMap.py --check`, and
  `turboc/scripts/checkTurboCpp.py` when `turboc/` changes.
- No new dependencies, no `friend`, no smart pointers, English only.

A, B and K are small and can start at once. C, D and E are independent. F follows
C, because the clipper is its first client. H and I save most of the work of
the later ones, since they stop the double writing of C++.

## Future work

### Stage A. Fatal errors do not end the process

1. `Logger::processFatalError` in C++ and Turbo C++ throws
   `VSDKFatalException`, as in Java and TypeScript, instead of `exit(1)`. The
   programs that need an exit code catch it in `main`. In Turbo C++ 3.0, which
   has no exceptions, the call stays, with a comment.
2. `GalerkinElement.fromFaceIndex` and `ParallelJacobiSolver.stopIfOutOfMemory`
   throw a fatal exception (the second one after its workers have stopped).
   rpkCpp decides the exit status: tell its maintainer before changing it.
3. `PolygonBoxClipper` (C++ and Turbo C++), `ScreenPolygon` and
   `ConvexWindowClipper` (Turbo C++) throw as Java does.
4. `VulkanError::checkResult` and `XmWidgetSupport::requireMotifShell` throw
   `VSDKFatalException`.
5. `ImagePersistence` of an `InputStream`: throw `ImageNotRecognizedException`
   instead of giving a test image, with the cause of the helper. `VoxelVolume`: catch only
   the exception of an index out of range.

Done when `exit` is only in `java/lang/System` and in the child process of
`ProcessBuilder`, in the library of the four ports.

### Stage B. Quick rule fixes and dead code

1. Remove the `friend` declarations of `cpp/vulkan14` and `cpp/opengl4`
   (`git grep -nE '^\s*friend ' -- cpp`): public accessors, or a constructor
   that sets the whole state.
2. Give the Java sources of `genericPolygonClipper` the package of their
   folder, with their imports in `java/` and in the projects that use it.
3. Delete the commented-out solver of `Torus.java`, and the note about it in
   `Torus.ts`.
4. Add `-Wall -Wextra` to the CMake build of `cpp/` for GCC and Clang, and fix
   what it reports, `base/` first. No `-Werror` until stage I.

### Stage C. Simpler hidden surface renderer

`WeilerAthertonPolygonClipper` merges the contacts of its operands, with a
tolerance relative to their size, and tells with `isLastClipAbandoned` if it
could not close a contour.

1. Count, over the scenes of the tests and the examples, how many clips
   `verifiedClip` repeats or gives to the half planes. If none, replace it by
   one clip and a cheap check of areas that reports through `Logger`.
2. Remove `isConsistentClip`, `trapezoids`, `clipByConvexPolygon`,
   `clipByHalfPlane` and `isOnExpectedSide` when nobody calls them, and correct
   the comment of `SCALE`.
3. Move the 2D measures (`signedArea`, `enclosedArea`, `perimeter`,
   `boundingBox`, `withoutDegenerateContours`) to a helper class of
   `genericPolygonClipper`.

Done when `HiddenSurfaceRendererTest` passes unchanged in the four ports and
its time does not get worse.

### Stage D. Reentrancy

1. Triangulation: one context object, created by each `triangulate` call of
   `MonotoneDecompositionTriangulator`, holds the tables of `_Construct`,
   `_Monotone` and `_RandomSegmentOrder`. Test: two threads triangulate at the
   same time and give the results of the serial runs.
2. `SpherePolyhedralCache` (C++, Turbo C++): the cache belongs to a renderer
   context instead of the process, or an entry is released only when no
   drawing uses it. Test: a full table while an entry is in use.
3. `_PolyhedralBoundedSolidEdge` and `_PolyhedralBoundedSolidHalfEdge`: the
   identifier counters belong to the solid. Look at their uses first: some
   reports print the identifiers.
4. `CsgCrossingMembershipFilter.membershipTest`: a parameter of the query, or
   an attribute of the CSG tree, with the current value as default.
5. Counters of the Galerkin solver (`GalerkinElement`, `Interaction`): move
   them to `GalerkinState`.
6. Boolean set operator: move its static fields and `ThreadLocal`s to
   `_SetOperationContext`. It is the largest step; it ends when the Java tests
   run in parallel inside one JVM
   (`junit.jupiter.execution.parallel.enabled=true` in
   `java/base/build.gradle`).

### Stage E. Console output through Logger

1. Classify the direct calls of `java/base`: traces of algorithms (behind their
   trace switch, or deleted), messages (to `Logger`), and reports of statistics
   (a method that writes to a given `PrintStream`). The same in the C++ cores
   and in `@vitral/base`.
2. Add a check next to `scripts/checkAttributeNames.py` that fails when a direct
   console call appears in a core outside an allow list.

### Stage F. One layer of tolerances and predicates

1. For each literal tolerance of the cores, record what it compares: lengths,
   areas, parameters or angles, in world or in normalized units.
2. Named tolerances, relative to a scale that the caller gives, in `common` or
   as an extension of `PolyhedralBoundedSolidNumericPolicy`.
3. Robust 2D predicates (orientation of three points, point on segment, crossing
   of segments) with one implementation, for the clipper, the triangulation and
   the hidden surface renderer. Start from `_PlanarPredicates` of the
   triangulation, which are exact.
4. The boundary representation and the raytracer go last, one package at a
   time, with the slow fuzz tests before and after.

Reference outputs are made again once per package, and their differences are
reviewed.

### Stage G. `Geometry` API

1. Containment: move the callers of `doContainmentTest` to `classifyPoint`, and
   remove it.
2. Rays: `queryFirstHit` is the entry point of new code; document
   `doIntersectionFirstHit` as the method that subclasses implement.
3. `QuadMesh`: keep its triangles between queries, and discard them when the
   mesh changes. Measure with the MIT scene `quadmesh_test`.

### Stage H. Convergence of `cpp/` and `turboc/`

1. A script that reports, for each file at the same path, the difference that
   remains after normalizing what the old compilers force (`bool` / `BOOLEAN`,
   loop indexes, `nullptr`, `override`, the namespace `java`).
2. Remove the real differences: port each fix to the tree that lacks it.
3. With the report, choose: generate `turboc/base` from `cpp/base` with a
   script, as `turboc/scripts/map_to_83.py` does with names; or write
   `cpp/base` in the common subset where it costs nothing, and share the files.

### Stage I. Automated checks

1. Run on each push, on a modern Linux: the build and fast tests of the four
   ports, the checks of `scripts/`, and those of stages E and H. The legacy
   machines stay on request ([portability.md](../portability.md)).
2. The parity check of [portParityPlan.md](portParityPlan.md), stage 5.
3. Then turn on `-Werror` for `cpp/base`.

### Stage K. Wrong results

Each step starts with a test that fails, in the four ports, and makes again the
reference outputs that it changes.

1. Solids: `split` sends each shell that the plane does not cut to its side.
2. Camera and gizmos: outcodes of the orthogonal volume in
   `clipLineCohenSutherlandCanonicVolume`, or remove the method, since
   `clipLineCohenSutherlandPlanes` does the same; `TranslateGizmo` moves along
   its own axes.
3. Images: average by area in `ImageProcessing.resize`, round in
   `Rasterizer2D.drawLine`, border of `NormalMap.importBumpMap`.
4. Texture coordinates and tangent of `Cone`, `Torus` and `InfinitePlane`, and
   tangent of the bottom of `Prism`.
5. `Jogl2ImageRenderer.deactivate` restores blending and texture.
6. Galerkin: the sum in `PowerAccumulator`, the sample point of
   `surfaceProjectedAreaToSamplePoint`, and the radiance not shot in
   `clusterRadianceToSamplePoint`. Then the two reports of section 5.
7. Materials: with the plan of [commonMaterialPlan.md](commonMaterialPlan.md),
   one by one, because they define the images of rpkCpp.
8. Java layer of C++ and Turbo C++, and what Rust copied from it: the list of
   [knownBugs.md](../knownBugs.md), with the output of JDK 17 as the expected one.
9. The eight names that `scripts/checkAttributeNames.py --all` reports, and the
   time limit of the slow TypeScript tests.

### Stage J. Documentation

`doc/ArchitectureAndDesignSpecification.doc`: write what is still true in
Markdown, and keep the binary as history only.
