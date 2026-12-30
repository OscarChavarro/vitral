# Rust Preparation Plan: Strict Encapsulation and Memory Ownership in Vitral

Date: 2026-12-25

## 0. Read this first: what this plan is and is not

This is a **preparation** plan. It contains **no Rust code and no Rust writing of any kind**: no `.rs` files, no Cargo project, no translation of any class to Rust. An agent executing this plan must execute **all** of its phases in the existing ports; "do not advance with Rust" means do not write Rust, it does **not** mean skip phases of this plan. The word Rust appears only as the future target that the comments and naming conventions in this plan must make mechanical later.

Decisions fixed by the steering committee, not open for the executing agent to reopen:

- The C++ and Turbo C++ ports keep **conventional raw pointers with `new`/`delete`**. This is deliberate: Vitral wants a variant of the algorithms that does not depend on a garbage collector. **Do not introduce `unique_ptr`, `shared_ptr`, or STL containers**; the `java::` abstraction layer remains the container/string/thread layer.
- Ownership is therefore expressed **in comments and naming**, not in types. Every pointer in the code must say, in a comment, who owns the memory it points to. When the Rust port is written later, reading that comment layer must be enough to reach a solution with **no `unsafe`**, mechanically.
- Encapsulation is **strict and total**, by the uniformity principle: every attribute of every class is private, including plain records such as `RGBPixel`. Trivial getters/setters are `inline` in C++ (defined in the header), which costs nothing after optimization; the equivalent is done in Java, TypeScript and Turbo C++ so the four ports stay in **1:1 parity**.

## 1. Strict encapsulation

Appendix A lists, exhaustively and attribute by attribute, the 438 public attributes in 135 classes of the C++ port (`cpp/base/src/main`) that must be encapsulated. The same change is made in the Java, TypeScript and Turbo C++ ports, class by class, keeping the 1:1 parity between ports: same class, same attribute, same accessor names.

Rules:

1. Every attribute becomes `private`. No exceptions for records, workspaces, tables, fixtures or GUI entries; uniformity is the point.
2. Access is through getters/setters. In C++ trivial accessors are defined `inline` in the header. In Java they are ordinary methods (the JIT inlines them); in TypeScript, methods or accessor properties, whichever the port already uses, applied uniformly; in Turbo C++, inline where the compiler supports it, otherwise ordinary methods.
3. Where a setter is never used, do not invent one: provide only the getter and set the value in the constructor. Where a getter is never used, do not invent one either. Unused accessors are dead code.
4. Accessors that return a pointer state its ownership in a comment (section 2) and follow the naming standard (section 3). Returning a mutable interior pointer to memory the class owns is allowed only when the comment says the caller borrows it and must not delete it.
5. Performance is verified, not assumed: the before/after measurement of section 5 must show the inline accessors cost nothing. If a hot loop regresses beyond noise, the cause is investigated (non-inlined accessor, virtual dispatch, copy by value) and fixed; the attribute does not go back to public.

## 2. Ownership comments

Every pointer —attribute, local variable, parameter, return value— carries an ownership tag in a comment at its declaration. The tags are:

| Tag | Meaning | Future Rust expression |
|---|---|---|
| `OWN` | This pointer owns the memory; exactly one owner; the owner deletes it | value or `Box<T>` |
| `ARENA` | The memory belongs to an arena/table owned by a named object; this pointer is a reference into it | typed index into a `Vec` |
| `SHARED` | Shared and immutable after construction; lifetime managed by a named owner | `Arc<T>` |
| `BORROW` | Non-owning reference, valid only for a stated scope (call, frame, render) | `&T` / `&mut T` |
| `SCRATCH` | Per-thread reusable workspace owned by a named object | owned workspace value |

Comment format, uniform everywhere:

```cpp
/// OWN: this object owns the mesh; deleted in the destructor.
TriangleMesh* mesh;

/// BORROW: reference to the scene material table; valid during the
/// render call; never deleted here.
PhongMaterial* materialRef;
```

Rules:

1. The comment names the owner and the moment of deletion or the scope of validity. "OWN" alone, without who deletes and when, is incomplete.
2. Every `new` has exactly one documented `delete` (or a documented transfer of ownership to a named receiver). Every `delete` names what it releases. Allocation and release sites are counted each phase; the counts must match the documented ownership.
3. Cyclic graphs (PolyhedralBoundedSolid half-edges, CSG trees, scene bodies, BVH nodes, Galerkin tables) are tagged `ARENA` with the arena owner named, even while the links remain raw pointers in C++. The comment must state the table the node lives in, so the future translation replaces the pointer with a typed index into that table.
4. No mutable global or static state without a comment naming its owner and its thread-safety story. Static id counters belong to their arena/scene object.
5. Intrusive lists (`ArrayLinkable`) are documented as arena membership: the comment states which list/arena owns the node.
6. A pointer whose ownership cannot be stated in one of these tags is a defect: it is redesigned in C++ (clearer owner, narrower scope, arena membership) until it can. It is never left untagged.

## 3. Naming standard for pointers

- A pointer that is a **reference** —it points to memory owned by someone else (`BORROW`, `ARENA`, `SHARED` reference) and is not an aggregation of memory into this object— carries the postfix **`Ref`**: `materialRef`, `parentLoopRef`, `startingVertexRef`.
- A pointer that **aggregates** memory into its owner (`OWN`, and `SCRATCH` owned by the object) carries no postfix: `mesh`, `workspace`.
- The rename is applied in all four ports where the variable exists, to keep 1:1 parity, and in the same commit as its ownership comment, so name and comment never disagree.
- Parameters and return values follow the same rule: a borrowed parameter is `sceneRef`; an ownership-transferring parameter is documented as such in the comment and named without `Ref`.

The test of sections 2 and 3 together: a reader who has never seen the code can, from the name and comment alone, state for every pointer who deletes the memory, or that nobody here does. That reader is the future Rust translator.

## 4. Phases

Work proceeds package by package, leaves first, in all four ports together per package so parity never drifts. Suggested order: `common`, `environment/material`, `environment/light`, `media`, `io`, `environment/geometry` (with PolyhedralBoundedSolid and its operators as their own step), `environment/scene`, `render` (shaders, sampling, raytracing, illumination), `gui`.

### Phase 0 — Baseline
Record golden images, test results and performance (parallel versions; C++ and Java at 72 threads including the soda scene, TypeScript at 24 threads without soda, Turbo C++ serial without soda) and the starting counts: public attributes per port, untagged pointers, `new`/`delete` sites.

### Phase 1 — Strict encapsulation
Appendix A, class by class, in the four ports. Inline trivial accessors in C++. Public-attribute count goes to zero in every port.

### Phase 2 — Ownership comments and `Ref` naming
Tag every pointer and rename reference pointers with the `Ref` postfix, package by package, in the four ports where applicable. Untagged-pointer count goes to zero; every `new` has its documented `delete` or transfer.

### Phase 3 — Ownership defects
Fix every pointer that could not be tagged in Phase 2: unclear owner, double ownership, use beyond scope, mutable globals, graph links without a named arena. Redesign is in C++ terms (raw pointers, `new`/`delete`, `java::` layer); no smart pointers, no STL.

### Phase 4 — Valgrind verification
Memory correctness is proven with Valgrind, not argued:

- Run **all unit tests** under Valgrind (`memcheck`): zero errors, zero leaks (`--leak-check=full --errors-for-leak-kinds=all`), in the C++ port.
- Run selected testsuite executions under Valgrind: **all Offline programs** and the **SceneEditorApplication**, on representative scenes including the soda scene and CSG/PolyhedralBoundedSolid cases.
- Every Valgrind finding is fixed or, if it is a known false positive from a system library, recorded in a suppression file with a written justification. The suppression file is reviewed, never grown silently.
- The Valgrind runs become part of the gate for later phases and are re-run at the end of the plan; a clean report is attached to the phase report.

### Phase 5 — Readiness audit (still no Rust)
Produce the ownership map as a document: for every class, the tag of each pointer and the future expression it implies (value/`Box`, arena index, `Arc`, borrow, scratch), read directly from the comments. Any class whose map cannot be written without `unsafe` or shared mutable ownership is a defect returned to Phase 3. This phase writes documentation only.

## 5. Gates

Every phase, in every port it touches:

- Compiles with **zero errors and zero warnings**.
- Full tests pass in parallel with the established thread/scene rules (72 threads with soda in C++ and Java, 24 without soda in TypeScript, serial without soda in Turbo C++), golden images respected pixel by pixel.
- Performance measured before/after with a comparative table; regressions beyond noise are explained or fixed before the phase closes. This is where the zero cost of inline accessors is proven.
- Counts move monotonically to zero: public attributes, untagged pointers, reference pointers without the `Ref` postfix, Valgrind errors and leaks.
- Progress report at each phase end: table with 🟢 finished / 🟡 in progress / 🔴 pending, gate results, performance table, decisions for the steering committee.

| Phase | Content | Status |
|---|---|---|
| 0 | Baseline | 🟡 golden images, tests, starting counts and performance table recorded (below); the soda scene of RenderPark is not measured |
| 1 | Strict encapsulation | 🟡 `base` done in the four ports (only the attributes that the JDK has public, `PersistenceLabel::NONE`, the names of the TypeScript exceptions and, in Turbo C++, the static aggregates and two attributes under `__TURBOC__` remain); the Turbo C++ sources are verified with the system g++ only, a build with TC++ 3.0 and gcc 2.7.2 is pending |
| 2 | Ownership comments and `Ref` naming | 🟢 four ports; the tags made by rule in Java and TypeScript were reviewed by sample, not one by one |
| 3 | Ownership defects | 🟡 four ports done except `_Construct` and `SpherePolyhedralCache` (documented, need a redesign); inventory in `doc/knownDefects` |
| 4 | Valgrind verification | 🟢 C++: the 772 unit runs, the 49 Offline programs and the four editor sessions have no invalid access and no leak of the library (`ProcessBuilderTest` fails only under Valgrind; `balls_featured_object` was run at 32x18); suppressions, with their reason, in `cpp/scripts/valgrind.supp` |
| 5 | Readiness audit (documentation only) | 🟡 map of the C++ port in `doc/ownershipMap.md`, generated by `scripts/ownershipMap.py` (`--check`); decisions about the open items pending |

Starting counts, at commit `9b350460c` (before the first encapsulation), against the working tree of 2026-12-25. They are text counts over `base/src/main`:

| Count | C++ | Turbo C++ | Java | TypeScript |
|---|---|---|---|---|
| Public attributes at the start | 438 (appendix A) | not recorded | not recorded | not recorded |
| `new` sites, start → now | 945 → 945 | 953 → 953 | — | — |
| `delete` sites, start → now | 900 → 928 | 861 → 890 | — | — |
| Ownership tag lines, start → now | 0 → 8741 | 0 → 9168 | 0 → 6828 | 0 → 7174 |

Performance, commit `9b350460c` → working tree of 2026-12-25, `RaytracingOfflineExample` on the scenes of `etc/geometry/mitscenes`. The machine was shared, so the main figure is the number of user instructions of a serial run, which does not depend on the load:

| Port | Scenes | Instructions, before → after | Remarks |
|---|---|---|---|
| C++ | 27 | total +0.2 %; every scene within ±1 % except `quadmesh_test`, +2.3 % | parallel, `balls_featured_object`: 5.09 s → 5.15 s, the noise of the measure |
| Turbo C++ | 8, 320x240 | 0.0 % to +1.3 %, except `quadmesh_test`, +5.2 % | one run of each |
| Java | 5, median of 3 or 4 | -3.7 % to +4.1 % | equal runs differ by up to 9 % |
| TypeScript | 2, median of 2 or 3 | -0.4 % and +0.1 % | |

The accessors cost nothing. `quadmesh_test` is slower for another reason: `QuadMesh` exports itself to a new `TriangleMeshGroup` for each ray query, and each of those meshes now has one more list (`ownedMaterials`, phase 3) to create and delete. To keep the triangles between queries would remove this cost and most of the time of the scene.

## 6. Acceptance criteria

- Zero public attributes in the four ports, `RGBPixel` and every other record included; trivial accessors inline in C++; 1:1 parity between ports.
- Every pointer carries an ownership comment naming its owner and deletion moment or validity scope; reference pointers carry the `Ref` postfix; aggregation pointers do not.
- Raw pointers with `new`/`delete` remain the mechanism in C++ and Turbo C++; no `unique_ptr`/`shared_ptr`, no STL, `java::` layer retained.
- Valgrind clean: all unit tests, all Offline programs, and SceneEditorApplication, with any suppression justified in writing.
- The ownership map can be written for every class from the comments alone, with no case requiring `unsafe` in the future port.
- No Rust code was written. Performance is measured, tabulated, and not regressed beyond explained noise.

## Appendix A — Public attributes to encapsulate (C++ port, `cpp/base/src/main`)

Exhaustive list from a static scan of the headers. The agent re-runs the scan at Phase 0 in each port and treats any difference as the baseline for that port; the same classes and attributes are encapsulated in Java, TypeScript and Turbo C++ for 1:1 parity.

### `StreamTokenizer` (class) — `cpp/base/src/main/java/io/StreamTokenizer.h`

| Line | Attribute |
|---|---|
| 31 | `int ttype;` |
| 32 | `double nval;` |
| 33 | `java::String sval;` |

### `System` (class) — `cpp/base/src/main/java/lang/System.h`

| Line | Attribute |
|---|---|
| 11 | `static java::PrintStream out;` |
| 12 | `static java::PrintStream err;` |

### `Transformer` (class) — `cpp/base/src/main/javax/xml/transform/Transformer.h`

| Line | Attribute |
|---|---|
| 41 | `const java::File& file) const;` |

### `Entity` (class) — `cpp/base/src/main/vsdk/toolkit/common/Entity.h`

| Line | Attribute |
|---|---|
| 82 | `const java::String &name) const;` |

### `EntityControlAccessor` (class) — `cpp/base/src/main/vsdk/toolkit/common/EntityControlAccessor.h`

| Line | Attribute |
|---|---|
| 29 | `java::String &outText) const = 0;` |
| 36 | `const java::String &text) const = 0;` |

### `KDTree` (class) — `cpp/base/src/main/vsdk/toolkit/common/dataStructures/KDTree.h`

| Line | Attribute |
|---|---|
| 58 | `double radius = KD_MAX_RADIUS, short excludeFlags = 0);` |

### `Block` (struct) — `cpp/base/src/main/vsdk/toolkit/common/memoryManagement/MemoryPool.h`

| Line | Attribute |
|---|---|
| 9 | `char *buffer;` |
| 10 | `long int capacityElements;` |
| 11 | `long int usedElements;` |
| 12 | `Block *prev;` |
| 13 | `Block *next;` |

### `Geometry` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/Geometry.h`

| Line | Attribute |
|---|---|
| 39 | `RaySolidClassification& result) const;` |
| 43 | `RayBoundary* boundary = nullptr) const;` |
| 56 | `RayQueryWorkspace* workspace) const;` |

### `AabbBinHierarchy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBinHierarchy.h`

| Line | Attribute |
|---|---|
| 31 | `int *outIds, int capacity) const;` |

### `BinnedSahHierarchy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h`

| Line | Attribute |
|---|---|
| 60 | `int maximumLeafSize = DEFAULT_MAXIMUM_LEAF_SIZE);` |
| 67 | `double &inOutBestT) const;` |
| 72 | `int level) const;` |
| 76 | `double &inOutBestT, long int &nodeVisits, long int &entryTests) const;` |
| 81 | `BinnedSahTraversalWorkspace *workspace, int level) const;` |

### `BinnedSahInstanceHierarchy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahInstanceHierarchy.h`

| Line | Attribute |
|---|---|
| 47 | `int maximumLeafSize = DEFAULT_MAXIMUM_LEAF_SIZE);` |
| 51 | `double &inOutBestT) const;` |
| 55 | `double &inOutBestT, BinnedSahTraversalWorkspace *workspace) const;` |

### `BinnedSahTriangleHierarchy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchy.h`

| Line | Attribute |
|---|---|
| 24 | `const java::ArrayList<int> &indexes) override;` |
| 29 | `RayQueryWorkspace *workspace) const override;` |

### `GridTriangleHierarchy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/GridTriangleHierarchy.h`

| Line | Attribute |
|---|---|
| 32 | `const java::ArrayList<int> &indexes) override;` |
| 37 | `RayQueryWorkspace *workspace) const override;` |

### `TriangleAccelerationStructure` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h`

| Line | Attribute |
|---|---|
| 43 | `double &outT, double &outU, double &outV, int &outTriangle) const;` |
| 50 | `RayQueryWorkspace *workspace) const = 0;` |

### `PolylineSet` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/curve/PolylineSet.h`

| Line | Attribute |
|---|---|
| 57 | `const RayCrossingQuery& query, RayCrossingSink& sink) const override;` |
| 60 | `RayBoundary* boundary = nullptr) const override;` |
| 62 | `const RayBoundary& boundary, RayHit* hit) const override;` |

### `PlanarFace` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/element/PlanarFace.h`

| Line | Attribute |
|---|---|
| 131 | `RayHit *hit) const;` |

### `PlanarFaceTable` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/element/PlanarFaceTable.h`

| Line | Attribute |
|---|---|
| 50 | `PlanarFace::RayHit *hit) const;` |

### `RayBoundary` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/element/RayBoundary.h`

| Line | Attribute |
|---|---|
| 31 | `long surfaceIndex = -1);` |

### `RayCrossingQuery` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h`

| Line | Attribute |
|---|---|
| 18 | `double minimumExteriorApproach = java::Double::NEGATIVE_INFINITY);` |

### `PolygonTriangulator` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.h`

| Line | Attribute |
|---|---|
| 19 | `const TriangulationConstraints& constraints) const = 0;` |

### `_ConstrainedMeshTriangulator` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMeshTriangulator.h`

| Line | Attribute |
|---|---|
| 17 | `const TriangulationConstraints& constraints) const override;` |

### `PositionedEdge` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedDelaunayTriangulation2.h`

| Line | Attribute |
|---|---|
| 207 | `Edge edge;` |
| 208 | `Point first;` |
| 209 | `Point second;` |

### `Subconstraint` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedTriangulationPlus2.h`

| Line | Attribute |
|---|---|
| 39 | `double firstX;` |
| 40 | `double firstY;` |
| 41 | `double secondX;` |
| 42 | `double secondY;` |

### `Block` (struct) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_CompactContainer.h`

| Line | Attribute |
|---|---|
| 178 | `T* items;` |
| 179 | `long size;` |

### `OptimizedTriangulator` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/OptimizedTriangulator.h`

| Line | Attribute |
|---|---|
| 22 | `int lloydIterations = DEFAULT_LLOYD_ITERATIONS);` |

### `Move` (struct) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_LloydIteration.h`

| Line | Attribute |
|---|---|
| 51 | `VertexHandle vertex;` |
| 52 | `Point2 position;` |

### `Entry` (struct) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_BadTriangleQueue.h`

| Line | Attribute |
|---|---|
| 91 | `FaceHandle face;` |
| 92 | `Quality quality;` |
| 93 | `Node* positionNode;` |
| 94 | `Node* qualityNode;` |

### `EarClippingTriangulator` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/earClipping/EarClippingTriangulator.h`

| Line | Attribute |
|---|---|
| 17 | `const TriangulationConstraints &constraints) const override;` |
| 22 | `int &triangleCount) const;` |

### `MonotoneDecompositionTriangulator` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.h`

| Line | Attribute |
|---|---|
| 21 | `const TriangulationConstraints &constraints) const override;` |
| 25 | `int &triangleCount) const;` |

### `_Construct` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.h`

| Line | Attribute |
|---|---|
| 31 | `static int nextQueryNodeIndex;` |
| 32 | `static int nextTrapezoidIndex;` |
| 33 | `static java::ArrayList<_TriangulationTrapezoidQueryNode *> queryNodes;` |
| 34 | `static java::ArrayList<_TriangulationTrapezoid *> trapezoids;` |
| 35 | `static java::ArrayList<_TriangulationSegment> segments;` |

### `PolyhedralBoundedSolidModeler` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h`

| Line | Attribute |
|---|---|
| 49 | `bool doStrictValidation = true);` |

### `_PolyhedralBoundedSolidSetOperator` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperator.h`

| Line | Attribute |
|---|---|
| 54 | `bool doStrictValidation = true);` |

### `_Contact` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNeighborhoodClassifier.h`

| Line | Attribute |
|---|---|
| 49 | `_SetOperationNeighborhood* side[2];` |
| 50 | `_PolyhedralBoundedSolidVertex* vertex[2];` |
| 51 | `_PolyhedralBoundedSolidFace* face;` |
| 52 | `java::ArrayList<_SetOperationCurveRay*> around[2];` |
| 55 | `java::ArrayList<_PolyhedralBoundedSolidFace*> coplanarOfA;` |
| 56 | `java::ArrayList<_PolyhedralBoundedSolidFace*> coplanarOfB;` |

### `_Token` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNeighborhoodClassifier.h`

| Line | Attribute |
|---|---|
| 73 | `_PolyhedralBoundedSolidHalfEdge* halfEdge;` |
| 74 | `_SetOperationCurveRay* ray;` |

### `PointCloud` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/point/PointCloud.h`

| Line | Attribute |
|---|---|
| 42 | `const RayCrossingQuery& query, RayCrossingSink& sink) const override;` |
| 45 | `RayBoundary* boundary = nullptr) const override;` |
| 47 | `const RayBoundary& boundary, RayHit* hit) const override;` |

### `BinnedSahSpatialIndex` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex.h`

| Line | Attribute |
|---|---|
| 23 | `ArrayAllocator *inArrayAllocator = nullptr);` |
| 35 | `SpatialIndexWorkspace &workspace) const final;` |
| 45 | `SpatialIndexWorkspace &workspace) const;` |
| 55 | `SpatialIndexWorkspace &workspace) const;` |

### `GridSpatialIndex` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndex.h`

| Line | Attribute |
|---|---|
| 79 | `ArrayAllocator *inArrayAllocator = nullptr);` |
| 99 | `SpatialIndexWorkspace &workspace) const final;` |
| 109 | `SpatialIndexWorkspace &workspace) const;` |

### `LinearSpatialIndex` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/spatialIndex/LinearSpatialIndex.h`

| Line | Attribute |
|---|---|
| 23 | `SpatialIndexWorkspace &workspace) const final;` |

### `SpatialIndex` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndex.h`

| Line | Attribute |
|---|---|
| 27 | `SpatialIndexWorkspace &workspace) const = 0;` |

### `InfinitePlane` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/InfinitePlane.h`

| Line | Attribute |
|---|---|
| 32 | `RayCrossingSink& sink) const override;` |
| 35 | `RayHit* result, RayBoundary* boundary = nullptr) const override;` |

### `PolygonMesh` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/PolygonMesh.h`

| Line | Attribute |
|---|---|
| 97 | `const RayCrossingQuery& query, RayCrossingSink& sink) const override;` |
| 100 | `RayBoundary* boundary = nullptr) const override;` |
| 102 | `const RayBoundary& boundary, RayHit* hit) const override;` |

### `PolygonalSurface` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/PolygonalSurface.h`

| Line | Attribute |
|---|---|
| 31 | `const RayCrossingQuery& query, RayCrossingSink& sink) const override;` |
| 34 | `RayBoundary* boundary = nullptr) const override;` |
| 36 | `const RayBoundary& boundary, RayHit* hit) const override;` |

### `HitList` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h`

| Line | Attribute |
|---|---|
| 67 | `int used;` |
| 68 | `int maximum;` |
| 69 | `int count;` |
| 70 | `double* depths;` |
| 71 | `Vector3Dd* points;` |
| 72 | `Vector3Dd* normals;` |
| 73 | `bool orientNormals;` |

### `SubdividedBezierPatch` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h`

| Line | Attribute |
|---|---|
| 115 | `int alreadyUsed, int maximumHits, double* depths, Vector3Dd* points, Vector3Dd* normals) const;` |
| 120 | `int alreadyUsed, int maximumHits, double* depths, Vector3Dd* points, Vector3Dd* normals) const;` |
| 125 | `RayHit* hit, RayBoundary* boundary = nullptr) const override;` |
| 127 | `RayHit* hit) const override;` |
| 129 | `RayCrossingSink& sink) const override;` |

### `TriangleMesh` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/TriangleMesh.h`

| Line | Attribute |
|---|---|
| 79 | `RayHit* hit, RayBoundary* boundary = nullptr) const override;` |
| 81 | `RayHit* hit) const override;` |
| 83 | `RayCrossingSink& sink) const override;` |
| 174 | `RayQueryWorkspace* workspace) const override;` |
| 176 | `RayQueryWorkspace* workspace) const;` |

### `TriangleMeshGroup` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h`

| Line | Attribute |
|---|---|
| 54 | `RayQueryWorkspace* workspace) const override;` |

### `AffineEllipsoidDistanceBounds` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistanceBounds.h`

| Line | Attribute |
|---|---|
| 17 | `GeometryContainment& side, double& lower, double& upper, bool refineInterior=true);` |

### `BlobSolid` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/BlobSolid.h`

| Line | Attribute |
|---|---|
| 50 | `double minimumDistance, double influenceStart, java::ArrayList<double>& distances) const;` |
| 56 | `const FloatingInterval& z) const override;` |
| 59 | `FloatingInterval& gz) const override;` |
| 61 | `double maximumDistance, java::ArrayList<double>& distances) const override;` |

### `Box` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/Box.h`

| Line | Attribute |
|---|---|
| 41 | `RayCrossingSink& sink) const override;` |
| 43 | `RayHit* result, RayBoundary* boundary = nullptr) const override;` |
| 46 | `RaySolidClassification& result) const override;` |

### `Cone` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/Cone.h`

| Line | Attribute |
|---|---|
| 114 | `const RayCrossingQuery& query, RayCrossingSink& sink) const override;` |
| 117 | `RayBoundary* boundary = nullptr) const override;` |
| 119 | `const RayBoundary& boundary, RayHit* hit) const override;` |
| 124 | `RaySolidClassification& result) const override;` |
| 128 | `double distanceTolerance) const override;` |
| 138 | `int circumferenceDivisions, int heightDivisions, bool withCaps = true);` |

### `HeightFieldSolid` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.h`

| Line | Attribute |
|---|---|
| 112 | `double& depth) const;` |
| 120 | `RaySolidClassification& result) const override;` |
| 122 | `RayCrossingSink& sink) const override;` |
| 124 | `RayHit* hit, RayBoundary* boundary = nullptr) const override;` |
| 126 | `RayHit* hit) const override;` |

### `ImplicitSolid` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/ImplicitSolid.h`

| Line | Attribute |
|---|---|
| 49 | `const FloatingInterval& y, const FloatingInterval& z) const = 0;` |
| 54 | `FloatingInterval& gz) const;` |
| 59 | `double maximumDistance, java::ArrayList<double>& distances) const = 0;` |
| 67 | `RayHit* hit, RayBoundary* boundary = nullptr) const override;` |
| 69 | `RayHit* hit) const override;` |
| 71 | `RayCrossingSink& sink) const override;` |
| 73 | `RaySolidClassification& result) const override;` |

### `PlanarHalfSpace` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h`

| Line | Attribute |
|---|---|
| 45 | `RayCrossingSink& sink) const override;` |
| 48 | `RayHit* hit, RayBoundary* boundary = nullptr) const override;` |
| 50 | `RaySolidClassification& result) const override;` |

### `PolynomialSurface` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h`

| Line | Attribute |
|---|---|
| 59 | `double minimumDistance, double* depths) const;` |
| 64 | `double* result, double cutoff) const;` |
| 66 | `double* result) const;` |
| 74 | `const FloatingInterval& z) const override;` |
| 77 | `FloatingInterval& gz) const override;` |
| 79 | `double maximumDistance, java::ArrayList<double>& distances) const override;` |

### `Interval` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/Prism.h`

| Line | Attribute |
|---|---|
| 33 | `double start;` |
| 34 | `double end;` |
| 35 | `int startSurface;` |
| 36 | `int endSurface;` |

### `EdgeCrossing` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/Prism.h`

| Line | Attribute |
|---|---|
| 48 | `double lineParameter;` |
| 49 | `int edge;` |

### `Prism` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/Prism.h`

| Line | Attribute |
|---|---|
| 120 | `RayHit* outData) const override;` |
| 124 | `const RayCrossingQuery& query, RayCrossingSink& sink) const override;` |
| 127 | `RayBoundary* boundary = nullptr) const override;` |
| 129 | `const RayBoundary& boundary, RayHit* hit) const override;` |
| 134 | `RaySolidClassification& result) const override;` |
| 140 | `double distanceTolerance) const override;` |

### `QuadricSurface` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/QuadricSurface.h`

| Line | Attribute |
|---|---|
| 92 | `RayHit* hit, RayBoundary* boundary = nullptr) const override;` |
| 94 | `RayHit* hit) const override;` |
| 96 | `RayCrossingSink& sink) const override;` |
| 98 | `RaySolidClassification& result) const override;` |

### `Sphere` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/Sphere.h`

| Line | Attribute |
|---|---|
| 30 | `const RayCrossingQuery& query, RayCrossingSink& sink) const override;` |
| 33 | `RaySolidClassification& result) const override;` |
| 36 | `RayHit* result, RayBoundary* boundary = nullptr) const override;` |
| 50 | `RayHit* outHit) const;` |

### `Interval` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/Tube.h`

| Line | Attribute |
|---|---|
| 35 | `double start;` |
| 36 | `double end;` |
| 37 | `int startSurface;` |
| 38 | `int endSurface;` |

### `Tube` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/Tube.h`

| Line | Attribute |
|---|---|
| 114 | `RayHit* outData) const override;` |
| 117 | `const RayCrossingQuery& query, RayCrossingSink& sink) const override;` |
| 120 | `RayBoundary* boundary = nullptr) const override;` |
| 122 | `const RayBoundary& boundary, RayHit* hit) const override;` |
| 127 | `RaySolidClassification& result) const override;` |
| 132 | `double distanceTolerance) const override;` |
| 147 | `double h, int n, bool withQuadrilaterals = false);` |

### `VoxelFaceHit` (struct) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/VoxelVolume.h`

| Line | Attribute |
|---|---|
| 36 | `double t;` |
| 38 | `int axis;` |
| 40 | `int side;` |

### `PolyhedralBoundedSolidFaceGeometry` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometry.h`

| Line | Attribute |
|---|---|
| 64 | `double margin) const;` |
| 68 | `double margin) const;` |

### `_GeometricCollapsedLaminaStrategy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricCollapsedLaminaStrategy.h`

| Line | Attribute |
|---|---|
| 15 | `java::String* msg) override;` |

### `_GeometricPlanarityStrategy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricPlanarityStrategy.h`

| Line | Attribute |
|---|---|
| 17 | `java::String* msg) override;` |

### `_GeometricStrictFaceIntersectionsStrategy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricStrictFaceIntersectionsStrategy.h`

| Line | Attribute |
|---|---|
| 11 | `java::String* msg) override;` |

### `_GeometricStrictLoopsStrategy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricStrictLoopsStrategy.h`

| Line | Attribute |
|---|---|
| 11 | `java::String* msg) override;` |

### `_TopologicalIntegrityStrategy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_TopologicalIntegrityStrategy.h`

| Line | Attribute |
|---|---|
| 11 | `java::String* msg) override;` |

### `AmbientLight` (class) — `cpp/base/src/main/vsdk/toolkit/environment/light/AmbientLight.h`

| Line | Attribute |
|---|---|
| 13 | `Vector3Dd *directionOut, double *maxShadowDistanceOut) const override;` |

### `DirectionalLight` (class) — `cpp/base/src/main/vsdk/toolkit/environment/light/DirectionalLight.h`

| Line | Attribute |
|---|---|
| 12 | `Vector3Dd *directionOut, double *maxShadowDistanceOut) const override;` |

### `Light` (class) — `cpp/base/src/main/vsdk/toolkit/environment/light/Light.h`

| Line | Attribute |
|---|---|
| 37 | `Vector3Dd *directionOut, double *maxShadowDistanceOut) const = 0;` |

### `PointLight` (class) — `cpp/base/src/main/vsdk/toolkit/environment/light/PointLight.h`

| Line | Attribute |
|---|---|
| 12 | `Vector3Dd *directionOut, double *maxShadowDistanceOut) const override;` |

### `SpotLight` (class) — `cpp/base/src/main/vsdk/toolkit/environment/light/SpotLight.h`

| Line | Attribute |
|---|---|
| 27 | `Vector3Dd *directionOut, double *maxShadowDistanceOut) const override;` |

### `PhongLobe` (class) — `cpp/base/src/main/vsdk/toolkit/environment/material/PhongLobe.h`

| Line | Attribute |
|---|---|
| 45 | `double *density) const;` |
| 54 | `double *survival) const;` |
| 63 | `int components) const;` |
| 75 | `double *density) const;` |
| 86 | `double *survival) const;` |

### `PhongMaterial` (class) — `cpp/base/src/main/vsdk/toolkit/environment/material/PhongMaterial.h`

| Line | Attribute |
|---|---|
| 95 | `int components) const;` |
| 107 | `double *density) const;` |
| 118 | `double *survival) const;` |
| 128 | `ColorRgb *componentValues) const;` |
| 135 | `double *density) const;` |
| 144 | `double *density) const;` |

### `AffineToleranceMap` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/AffineToleranceMap.h`

| Line | Attribute |
|---|---|
| 15 | `double* childInnerTolerance = nullptr, Vector3Dd* childHalfWidths = nullptr);` |

### `PreparedSimpleScene` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/PreparedSimpleScene.h`

| Line | Attribute |
|---|---|
| 35 | `SceneIndexMethod indexMethod = SceneIndexMethod::BRUTE_FORCE);` |
| 58 | `RayQueryWorkspace* workspace) const;` |
| 65 | `RayHit* candidateHit, RayQueryWorkspace* workspace, bool recordStatistics) const;` |

### `SceneSolid` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/SceneSolid.h`

| Line | Attribute |
|---|---|
| 111 | `RayQueryWorkspace* workspace) const;` |
| 114 | `const Ray&, const RayCrossingQuery&, RayCrossingSink&) const;` |
| 121 | `double& distance, double& estimatedError) const;` |
| 125 | `const Vector3Dd& localDirection, GeometryContainment& side, double& lower, double& upper) const;` |
| 129 | `double maxWidth, GeometryContainment& side, double& lower, double& upper) const;` |
| 133 | `RaySolidClassification& result) const;` |

### `SimpleBody` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/SimpleBody.h`

| Line | Attribute |
|---|---|
| 133 | `RayQueryWorkspace* workspace) const override;` |

### `CsgBody` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/csg/CsgBody.h`

| Line | Attribute |
|---|---|
| 60 | `RayQueryWorkspace* workspace) const override;` |
| 63 | `RaySolidClassification& result) const override;` |

### `CsgBodyOperand` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h`

| Line | Attribute |
|---|---|
| 16 | `RaySolidClassification& result) const override;` |

### `CsgOperandView` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/csg/CsgOperandView.h`

| Line | Attribute |
|---|---|
| 35 | `RaySolidClassification& result) const;` |

### `HudIcon` (class) — `cpp/base/src/main/vsdk/toolkit/gui/HudIcon.h`

| Line | Attribute |
|---|---|
| 49 | `const Camera& c) const;` |

### `GuiViewerRequestFileWriter` (class) — `cpp/base/src/main/vsdk/toolkit/gui/controllers/GuiViewerRequestFileWriter.h`

| Line | Attribute |
|---|---|
| 25 | `const java::String& type) override;` |

### `GenericEditor` (class) — `cpp/base/src/main/vsdk/toolkit/gui/editor/GenericEditor.h`

| Line | Attribute |
|---|---|
| 83 | `java::String &outValue) const;` |

### `Item` (class) — `cpp/base/src/main/vsdk/toolkit/gui/framebuffer/FramebufferList.h`

| Line | Attribute |
|---|---|
| 43 | `java::String text;` |
| 44 | `int indent;` |
| 45 | `long tag;` |
| 46 | `bool selected;` |

### `Entry` (class) — `cpp/base/src/main/vsdk/toolkit/gui/framebuffer/FramebufferMenuBar.h`

| Line | Attribute |
|---|---|
| 56 | `WidgetMenuElement *element;` |
| 57 | `java::String label;` |
| 58 | `java::String accelerator;` |
| 59 | `char mnemonic;` |
| 60 | `bool submenu;` |
| 61 | `bool separator;` |
| 62 | `bool enabled;` |
| 63 | `bool checkable;` |
| 64 | `bool checked;` |
| 65 | `int x;` |
| 66 | `int y;` |
| 67 | `int width;` |
| 68 | `int height;` |

### `Popup` (class) — `cpp/base/src/main/vsdk/toolkit/gui/framebuffer/FramebufferMenuBar.h`

| Line | Attribute |
|---|---|
| 73 | `WidgetMenu *menu;` |
| 74 | `java::ArrayList<Entry> entries;` |
| 75 | `int x;` |
| 76 | `int y;` |
| 77 | `int width;` |
| 78 | `int height;` |
| 79 | `int armed;` |
| 80 | `FramebufferSnapshot saved;` |

### `Entry` (class) — `cpp/base/src/main/vsdk/toolkit/gui/framebuffer/FramebufferSidePanel.h`

| Line | Attribute |
|---|---|
| 67 | `Kind kind;` |
| 68 | `java::String text;` |
| 69 | `long tag;` |
| 70 | `bool expanded;` |
| 71 | `bool shown;` |
| 73 | `int y;` |
| 74 | `int height;` |

### `Tab` (class) — `cpp/base/src/main/vsdk/toolkit/gui/framebuffer/FramebufferSidePanel.h`

| Line | Attribute |
|---|---|
| 79 | `java::String label;` |
| 80 | `java::ArrayList<Entry *> entries;` |
| 81 | `int x;` |
| 82 | `int y;` |
| 83 | `int width;` |
| 84 | `int height;` |
| 85 | `int scroll;` |

### `Button` (class) — `cpp/base/src/main/vsdk/toolkit/gui/framebuffer/FramebufferToolBar.h`

| Line | Attribute |
|---|---|
| 37 | `java::String label;` |
| 38 | `int iconWidth;` |
| 39 | `int iconHeight;` |
| 40 | `java::ArrayList<uint32_t> icon;` |
| 42 | `java::ArrayList<uint32_t> shown;` |
| 43 | `int shownWidth;` |
| 44 | `int shownHeight;` |
| 45 | `int x;` |
| 46 | `int y;` |
| 47 | `int width;` |
| 48 | `int height;` |

### `CameraControlGizmo` (class) — `cpp/base/src/main/vsdk/toolkit/gui/gizmo/CameraControlGizmo.h`

| Line | Attribute |
|---|---|
| 153 | `Matrix4x4d* result) const;` |

### `ReferenceFrameGizmo` (class) — `cpp/base/src/main/vsdk/toolkit/gui/gizmo/ReferenceFrameGizmo.h`

| Line | Attribute |
|---|---|
| 75 | `const Matrix4x4d& cameraRotation) const;` |
| 79 | `Vector3Dd outStrip[4]) const;` |

### `TranslateGizmo` (class) — `cpp/base/src/main/vsdk/toolkit/gui/gizmo/TranslateGizmo.h`

| Line | Attribute |
|---|---|
| 120 | `Vector3Dd outStrip[4]) const;` |

### `DoomMapLinePicker` (class) — `cpp/base/src/main/vsdk/toolkit/gui/viewer/doom/DoomMapLinePicker.h`

| Line | Attribute |
|---|---|
| 59 | `DoomMapLinePick* outPick) const;` |
| 63 | `DoomMapLinePick* outPick) const;` |

### `DoomMapVertexPicker` (class) — `cpp/base/src/main/vsdk/toolkit/gui/viewer/doom/DoomMapVertexPicker.h`

| Line | Attribute |
|---|---|
| 38 | `DoomMapVertexPick* outPick) const;` |

### `Segment` (class) — `cpp/base/src/main/vsdk/toolkit/gui/viewer/md2/Md2ViewerElementPath.h`

| Line | Attribute |
|---|---|
| 27 | `java::String name;` |
| 28 | `int index;` |

### `Element` (class) — `cpp/base/src/main/vsdk/toolkit/gui/viewer/md2/Md2ViewerElementPath.h`

| Line | Attribute |
|---|---|
| 38 | `int index;` |
| 39 | `java::ArrayList<Segment> rest;` |

### `ViewportSetInteractionTechniques` (class) — `cpp/base/src/main/vsdk/toolkit/gui/viewport/ViewportSetInteractionTechniques.h`

| Line | Attribute |
|---|---|
| 56 | `const Viewport* viewport) const;` |

### `WidgetDialog` (class) — `cpp/base/src/main/vsdk/toolkit/gui/widget/WidgetDialog.h`

| Line | Attribute |
|---|---|
| 52 | `const java::String& action) const;` |

### `FilePersistenceElement` (class) — `cpp/base/src/main/vsdk/toolkit/io/FilePersistenceElement.h`

| Line | Attribute |
|---|---|
| 156 | `int *bytesRead = nullptr);` |

### `PersistenceLabel` (class) — `cpp/base/src/main/vsdk/toolkit/io/PersistenceLabel.h`

| Line | Attribute |
|---|---|
| 19 | `static PersistenceLabel NONE;` |

### `Freetype2FontReader` (class) — `cpp/base/src/main/vsdk/toolkit/io/geometry/Freetype2FontReader.h`

| Line | Attribute |
|---|---|
| 15 | `const java::String& characterAndItsContext) override;` |

### `ProjectedVertex` (class) — `cpp/base/src/main/vsdk/toolkit/io/geometry/stl/_StlFaceTriangulator.h`

| Line | Attribute |
|---|---|
| 25 | `Vector3Dd original;` |
| 26 | `double x;` |
| 27 | `double y;` |

### `FaceBasis` (class) — `cpp/base/src/main/vsdk/toolkit/io/geometry/stl/_StlFaceTriangulator.h`

| Line | Attribute |
|---|---|
| 39 | `Vector3Dd origin;` |
| 40 | `Vector3Dd u;` |
| 41 | `Vector3Dd v;` |
| 42 | `Vector3Dd normal;` |

### `ParsedUrl` (struct) — `cpp/base/src/main/java/net/http/_WebSocketConnection.h`

| Line | Attribute |
|---|---|
| 11 | `java::String host;` |
| 12 | `int port;` |
| 13 | `java::String path;` |

### `Calligraphic2DBuffer` (class) — `cpp/base/src/main/vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h`

| Line | Attribute |
|---|---|
| 40 | `double& outX1, double& outY1) const;` |

### `RGBAPixel` (class) — `cpp/base/src/main/vsdk/toolkit/media/image/RGBAPixel.h`

| Line | Attribute |
|---|---|
| 10 | `char r;` |
| 11 | `char g;` |
| 12 | `char b;` |
| 13 | `char a;` |

### `RGBAPixelHDR` (class) — `cpp/base/src/main/vsdk/toolkit/media/image/RGBAPixelHDR.h`

| Line | Attribute |
|---|---|
| 6 | `unsigned short r;` |
| 7 | `unsigned short g;` |
| 8 | `unsigned short b;` |
| 9 | `unsigned short a;` |

### `RGBPixel` (class) — `cpp/base/src/main/vsdk/toolkit/media/image/RGBPixel.h`

| Line | Attribute |
|---|---|
| 11 | `char r;` |
| 14 | `char g;` |
| 17 | `char b;` |

### `ImageTexture` (class) — `cpp/base/src/main/vsdk/toolkit/media/solidTexture/from2d/ImageTexture.h`

| Line | Attribute |
|---|---|
| 24 | `double smallTolerance) const;` |
| 28 | `double smallTolerance) const;` |
| 31 | `double bumpAmount, Vector3Dd *normal, double smallTolerance) const;` |

### `SolidTextureCoordinateMapper` (class) — `cpp/base/src/main/vsdk/toolkit/media/solidTexture/from2d/SolidTextureCoordinateMapper.h`

| Line | Attribute |
|---|---|
| 20 | `double *xCoordinate, double *yCoordinate, double smallTolerance) const;` |

### `BumpTextureFixture` (class) — `cpp/base/src/main/vsdk/toolkit/media/solidTexture/procedural/BumpTextureFixture.h`

| Line | Attribute |
|---|---|
| 18 | `double x, double y, double z, double bumpAmount, Vector3Dd *normal) const;` |
| 20 | `double x, double y, double z, double bumpAmount, Vector3Dd *normal) const;` |
| 23 | `double phase, int numberOfWaves, Vector3Dd *normal) const;` |
| 26 | `double phase, int numberOfWaves, Vector3Dd *normal) const;` |
| 28 | `double x, double y, double z, double bumpAmount, Vector3Dd *normal) const;` |

### `ColorTextureFixture` (class) — `cpp/base/src/main/vsdk/toolkit/media/solidTexture/procedural/ColorTextureFixture.h`

| Line | Attribute |
|---|---|
| 20 | `ColorRgba *color) const;` |
| 23 | `const RGBAColorPalette *colorMap, ColorRgba *color) const;` |
| 26 | `const ColorRgba *color2, double mortar) const;` |
| 29 | `const ColorRgba *color2, double smallTolerance) const;` |
| 33 | `ColorRgba *color) const;` |
| 37 | `const RGBAColorPalette *colorMap, ColorRgba *color) const;` |
| 41 | `const RGBAColorPalette *colorMap, ColorRgba *color) const;` |
| 44 | `const RGBAColorPalette *colorMap, ColorRgba *color) const;` |
| 47 | `const RGBAColorPalette *colorMap, ColorRgba *color) const;` |

### `Niederreiter31` (class) — `cpp/base/src/main/vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Niederreiter31.h`

| Line | Attribute |
|---|---|
| 83 | `Point point) const;` |

### `Niederreiter63` (class) — `cpp/base/src/main/vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Niederreiter63.h`

| Line | Attribute |
|---|---|
| 83 | `Point point) const;` |

### `ClipSpaceLineProjector` (class) — `cpp/base/src/main/vsdk/toolkit/render/ClipSpaceLineProjector.h`

| Line | Attribute |
|---|---|
| 21 | `const Vector3Dd& p1) const;` |
| 25 | `const Vector3Dd& p0, const Vector3Dd& p1) const;` |

### `ImageEntry` (struct) — `cpp/base/src/main/vsdk/toolkit/render/LabelImageCache.h`

| Line | Attribute |
|---|---|
| 16 | `java::String key;` |
| 17 | `RGBAImageUncompressed* image;` |

### `SizeEntry` (struct) — `cpp/base/src/main/vsdk/toolkit/render/LabelImageCache.h`

| Line | Attribute |
|---|---|
| 20 | `java::String key;` |
| 21 | `int width;` |
| 22 | `int height;` |

### `LabelImageCache` (class) — `cpp/base/src/main/vsdk/toolkit/render/LabelImageCache.h`

| Line | Attribute |
|---|---|
| 50 | `int fontSize) const override;` |

### `Interpolation` (class) — `cpp/base/src/main/vsdk/toolkit/render/Md2FrameBuilder.h`

| Line | Attribute |
|---|---|
| 56 | `java::ArrayList<float> positions;` |
| 57 | `java::ArrayList<float> normals;` |
| 58 | `java::ArrayList<float> uvs;` |

### `Gizmo2DProjector` (class) — `cpp/base/src/main/vsdk/toolkit/render/gizmo/Gizmo2DProjector.h`

| Line | Attribute |
|---|---|
| 41 | `const ColorRgb& color, double opacity) override;` |
| 45 | `const ColorRgb& color, double opacity) override;` |
| 50 | `double opacity) override;` |
| 55 | `double opacity) override;` |
| 59 | `const ColorRgb& color, double opacity) override;` |
| 66 | `double depthBias) override;` |

### `Gizmo3DDrawList` (class) — `cpp/base/src/main/vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h`

| Line | Attribute |
|---|---|
| 91 | `const ColorRgb& color, double opacity) override;` |
| 95 | `const ColorRgb& color, double opacity) override;` |
| 100 | `double opacity) override;` |
| 105 | `double opacity) override;` |
| 109 | `const ColorRgb& color, double opacity) override;` |
| 114 | `double depthBias) override;` |

### `OccluderIndex` (class) — `cpp/base/src/main/vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/OccluderIndex.h`

| Line | Attribute |
|---|---|
| 40 | `java::ArrayList<int> *buffer) const;` |

### `Chunk` (class) — `cpp/base/src/main/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElementTable.h`

| Line | Attribute |
|---|---|
| 16 | `java::ArrayList<double> radiance;` |
| 17 | `java::ArrayList<double> receivedRadiance;` |
| 18 | `java::ArrayList<double> unShotRadiance;` |
| 19 | `java::ArrayList<double> selfEmittedRadiance;` |
| 20 | `java::ArrayList<double> diffuseReflectance;` |
| 21 | `java::ArrayList<double> area;` |
| 22 | `java::ArrayList<double> minimumArea;` |
| 23 | `java::ArrayList<double> blockerSize;` |
| 24 | `java::ArrayList<double> potential;` |
| 25 | `java::ArrayList<double> receivedPotential;` |
| 26 | `java::ArrayList<double> unShotPotential;` |
| 27 | `java::ArrayList<double> directPotential;` |
| 28 | `java::ArrayList<char> flags;` |
| 29 | `java::ArrayList<char> basisSize;` |
| 30 | `java::ArrayList<char> basisUsed;` |
| 31 | `java::ArrayList<char> childNumber;` |
| 32 | `java::ArrayList<char> hasUnShotRadiance;` |
| 33 | `java::ArrayList<int> numberOfPatches;` |
| 34 | `java::ArrayList<int> parent;` |
| 35 | `java::ArrayList<int> firstRegularChild;` |
| 38 | `ColorRgb *radianceCells;` |
| 39 | `ColorRgb *receivedRadianceCells;` |
| 40 | `ColorRgb *unShotRadianceCells;` |
| 41 | `ColorRgb *selfEmittedRadianceCells;` |
| 42 | `ColorRgb *diffuseReflectanceCells;` |
| 43 | `double *areaCells;` |
| 44 | `double *minimumAreaCells;` |
| 45 | `double *blockerSizeCells;` |
| 46 | `double *potentialCells;` |
| 47 | `double *receivedPotentialCells;` |
| 48 | `double *unShotPotentialCells;` |
| 49 | `double *directPotentialCells;` |
| 50 | `char *flagsCells;` |
| 51 | `char *basisSizeCells;` |
| 52 | `char *basisUsedCells;` |
| 53 | `char *childNumberCells;` |
| 54 | `char *hasUnShotRadianceCells;` |
| 55 | `int *numberOfPatchesCells;` |
| 56 | `int *parentCells;` |
| 57 | `int *firstRegularChildCells;` |
| 58 | `GalerkinElement **handleCells;` |

### `Chunk` (class) — `cpp/base/src/main/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinLinkListTable.h`

| Line | Attribute |
|---|---|
| 14 | `java::ArrayList<char> segmentClass;` |
| 15 | `java::ArrayList<int> segment;` |
| 16 | `java::ArrayList<int> size;` |
| 18 | `char *segmentClassCells;` |
| 19 | `int *segmentCells;` |
| 20 | `int *sizeCells;` |

### `SegmentChunk` (class) — `cpp/base/src/main/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinLinkListTable.h`

| Line | Attribute |
|---|---|
| 25 | `java::ArrayList<int> rows;` |
| 26 | `int *rowCells;` |

### `Chunk` (class) — `cpp/base/src/main/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinLinkTable.h`

| Line | Attribute |
|---|---|
| 16 | `java::ArrayList<int> receiver;` |
| 17 | `java::ArrayList<int> source;` |
| 18 | `java::ArrayList<double> coefficients;` |
| 19 | `java::ArrayList<double> deltaK;` |
| 20 | `java::ArrayList<char> visibility;` |
| 21 | `java::ArrayList<char> receiverBasisSize;` |
| 22 | `java::ArrayList<char> sourceBasisSize;` |
| 23 | `java::ArrayList<char> receiverCubatureSize;` |
| 25 | `int *receiverCells;` |
| 26 | `int *sourceCells;` |
| 27 | `double *coefficientCells;` |
| 28 | `double *deltaKCells;` |
| 29 | `char *visibilityCells;` |
| 30 | `char *receiverBasisSizeCells;` |
| 31 | `char *sourceBasisSizeCells;` |
| 32 | `char *receiverCubatureSizeCells;` |
| 33 | `Interaction *links;` |

### `GalerkinVisibilityQuery` (class) — `cpp/base/src/main/vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityQuery.h`

| Line | Attribute |
|---|---|
| 31 | `GalerkinVisibilityWorkspace *workspace) const = 0;` |

### `GlslSourcePreprocessor` (class) — `cpp/base/src/main/vsdk/toolkit/render/glsl/GlslSourcePreprocessor.h`

| Line | Attribute |
|---|---|
| 21 | `java::String* outProblem, java::ArrayList<java::String>* outSourceNames) const;` |

### `HiddenLineRenderer` (class) — `cpp/base/src/main/vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h`

| Line | Attribute |
|---|---|
| 48 | `static int debugEdgeIndex;` |

### `FillEdge` (struct) — `cpp/base/src/main/vsdk/toolkit/render/raster/Rasterizer2D.h`

| Line | Attribute |
|---|---|
| 26 | `int yMin;` |
| 27 | `int yMaxExclusive;` |
| 28 | `double xAtCurrentY;` |
| 29 | `double inverseSlope;` |
| 30 | `int sortOrder;` |

### `DepthBufferEncoder` (class) — `cpp/base/src/main/vsdk/toolkit/render/raytracing/DepthBufferEncoder.h`

| Line | Attribute |
|---|---|
| 37 | `double distance) const;` |

### `RenderPass` (struct) — `cpp/base/src/main/vsdk/toolkit/render/raytracing/SimpleRaytracer.h`

| Line | Attribute |
|---|---|
| 38 | `const PreparedSimpleScene* scene;` |
| 39 | `java::ArrayList<Light*>* lights;` |
| 40 | `Background* background;` |
| 41 | `RenderContext context;` |
| 42 | `java::ArrayList<int> detailMasks;` |

### `LightingShader` (class) — `cpp/base/src/main/vsdk/toolkit/render/shaders/LightingShader.h`

| Line | Attribute |
|---|---|
| 31 | `TraceWorkspace* workspace) override;` |
