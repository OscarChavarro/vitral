# Rust Preparation Plan: Encapsulation and Memory Ownership in the Vitral C++ Port

Date: 2026-12-25
Scope: **C++ port only** (`cpp/base`). Audit of every public attribute that breaks encapsulation, and a memory-ownership scheme that makes the future Rust port (safe memory, no `unsafe`) a translation instead of a redesign. Other ports are not touched; they follow after the C++ result is proven, per the established protocol.

Context: the generic raytracing interface is now migrated to the four ports. Plan documents in the repositories will be removed or replaced by a summary of how the current implementation was built from the bibliographic sources and the contract changes; this plan therefore records decisions and evidence, not aspirations.

## 1. Audit summary (measured 2026-12-25, `cpp/base/src/main`, 1,370 headers)

- **979 public attributes in 245 classes/structs** break encapsulation (full list in Appendix A).
- Concentration: `environment/geometry` 405, `render/globalIllumination` 102, `gui/framebuffer` 68, `render/hiddenLine` 53, `environment/scene` 36, `io/geometry` 34.
- 265 of the public attributes are raw pointers.
- Ownership today: ~1,298 `new` and ~1,067 `delete` sites in `cpp/base/src/main`; **zero** `std::unique_ptr`, zero `std::shared_ptr`. There is a home-grown `SharedPointer` and a `MemoryPool`/`ArrayAllocator` in `common/memoryManagement`, and intrusive `ArrayLinkable` lists (7 headers).
- PolyhedralBoundedSolid node classes expose their graph links publicly: `_PolyhedralBoundedSolidHalfEdge` (`parentLoop`, `parentEdge`, `startingVertex`, `id`), and similarly edge/face/loop/vertex nodes, plus the boolean-operator contexts (`_SetOperationContext` 10, `_SetOperationCurveRay` 12). These are the hardest cases for Rust, because they are cyclic graphs of mutable nodes.

Not every public attribute is equal. The audit classifies each one (Appendix A, disposition column):

| Category | Meaning | Rust target |
|---|---|---|
| encapsulate | Entity with invariants; make private, add getter/setter or make immutable | private field + methods |
| encapsulate + ownership tag | Public raw pointer; encapsulate and declare who owns the pointee | `Box<T>`, index, or borrow |
| arena index (graph node) | Cyclic graph link (half-edge B-rep, CSG, scene graph) | typed index into an arena (`Vec<Node>`) |
| SoA column (table) | Flat table/chunk storage (Galerkin tables) | `Vec<T>` column in a struct of arrays |
| scratch record | Workspace/context/cache mutated by one thread | plain struct, `pub` fields acceptable |

Plain data records with no invariants (hit records, path vertices, configuration values) may keep public fields in C++ **only** if renamed/documented as records; in Rust they become plain structs. Everything else goes private. The rule for the agent: when in doubt, encapsulate; a getter is cheap, a public invariant is forever.

## 2. Memory ownership scheme

Every pointer in the C++ port gets exactly one of five ownership tags, written in the code (comment or type) so the Rust translation is mechanical:

| Tag | C++ expression | Rust expression | Rule |
|---|---|---|---|
| OWN | sole owner; `std::unique_ptr<T>` or value member | `Box<T>` or value | exactly one owner; destruction is automatic |
| ARENA | owner is a table/arena; users hold a typed index (`HalfEdgeId`, `FaceId`, `PrimitiveId`) | `Vec<Node>` + newtype index | cyclic graphs live here; no raw node pointers escape |
| SHARED | genuinely shared, immutable after build (prepared scenes, textures, materials) | `Arc<T>` | shared only when immutable; mutable sharing is redesigned, not tagged |
| BORROW | non-owning view, valid for the call or the render | `&T` / `&mut T` with a lifetime | never stored beyond the documented scope; never deleted |
| SCRATCH | per-thread workspace, reused buffers | owned `Vec<T>` in a workspace struct | one thread owns it; passed explicitly, never global |

Hard rules:

1. No owning raw pointer survives this plan. `new`/`delete` pairs become OWN, ARENA, or SCRATCH.
2. No mutable global or static state. Static counters (ids) become fields of the owning arena/scene. This is also a thread-safety requirement for the parallel raytracers.
3. Graph nodes (PolyhedralBoundedSolid half-edges, CSG trees, scene bodies, BVH nodes) are ARENA: the solid owns `Vec<Vertex>`, `Vec<HalfEdge>`, `Vec<Edge>`, `Vec<Loop>`, `Vec<Face>`; links are typed indices, not pointers. Euler operators become functions over the arena taking indices. This is the single most important preparation for Rust: it removes cycles, aliasing, and use-after-free by construction, and it usually speeds up traversal through cache locality.
4. Intrusive lists (`ArrayLinkable`) are replaced by index links inside the arena or by `Vec<Id>` orderings; the list-owner/list-index pair disappears.
5. Prepared/baked scenes are immutable SHARED values: flat numeric tables, uploadable to Vulkan buffers and shareable across threads and, in Rust, across `Arc`.
6. Workspaces are SCRATCH values passed explicitly (the existing `TraceWorkspace`/`SpatialIndexWorkspace` pattern), one per thread, never shared, never global.
7. Every public getter returning a pointer states its tag; returning a mutable interior pointer is forbidden unless the class is a documented record.

## 3. Phases (C++ only)

### Phase 0 — Baseline
Freeze golden images and performance (parallel versions, soda included in C++ at 72 threads), and record the audit numbers of section 1 as the coupling baseline: 979 public attributes, 265 public raw pointers, ~1,298 `new` / ~1,067 `delete`.

### Phase 1 — Records vs entities
Classify every class in Appendix A as record (plain data, public fields documented) or entity (encapsulate). No behavior change; the classification is reviewed before code moves.

### Phase 2 — Encapsulation sweep, leaf packages first
Make attributes private with getters/setters (or immutability where setters are never used), package by package from leaves upward: `common`, `environment/material`, `environment/light`, `media`, `io`, `render` (shaders, sampling, raytracing, illumination), `gui`. Public raw pointers get ownership tags in the same commit.

### Phase 3 — Ownership conversion
Replace owning raw pointers with OWN (`unique_ptr`/value), SHARED (immutable), BORROW (documented views), SCRATCH (workspaces). Delete the home-grown `SharedPointer` if no SHARED case needs it, or document why it stays. `new`/`delete` count must fall monotonically.

### Phase 4 — PolyhedralBoundedSolid arena
The hard core. Convert vertex/half-edge/edge/loop/face nodes to arena tables with typed indices; Euler operators and boolean/slicing operators work on indices; intrusive lists disappear. Public graph links (`parentLoop`, `parentEdge`, `startingVertex`, twins, mirrors) become index fields behind accessors on the solid. Golden images and the solid test corpus must be bit-identical; performance measured before/after, since arena locality should help, not hurt.

### Phase 5 — Remaining graphs
CSG trees, scene bodies/groups, BVH/spatial-index nodes, Galerkin element/link tables (already SoA-leaning), triangulation structures: same ARENA treatment, in that order of risk.

### Phase 6 — Rust-readiness proof
Write the ownership map: for every class, its Rust expression (value, `Box`, `Arc`, arena+index, borrow, scratch). Any class that cannot be expressed without `unsafe` or `Rc<RefCell>` is a defect to fix in C++, not a problem to export. Optionally, translate one leaf package (e.g. `common/color` or `environment/material`) to Rust as a spike and report friction.

## 4. Gates

Every phase, scoped to the C++ port:

- Compiles with **zero errors and zero warnings**.
- Full tests pass **in parallel (72 threads, soda scene included)**, golden images respected pixel by pixel.
- Performance measured before/after with a comparative table; regressions beyond noise are explained or fixed before the phase closes.
- Audit metrics move monotonically: public attributes, public raw pointers, `new`/`delete` sites, mutable statics. A phase that increases any of them fails.
- Progress report at each phase end: table with 🟢 finished / 🟡 in progress / 🔴 pending, gate results, performance table, decisions for the steering committee.

| Phase | Content | C++ |
|---|---|---|
| 0 | Baseline | 🔴 |
| 1 | Records vs entities | 🔴 |
| 2 | Encapsulation sweep | 🔴 |
| 3 | Ownership conversion | 🔴 |
| 4 | PolyhedralBoundedSolid arena | 🔴 |
| 5 | Remaining graphs | 🔴 |
| 6 | Rust-readiness proof | 🔴 |

## 5. Acceptance criteria

- Zero public attributes outside documented plain-data records; zero public raw pointers.
- Every pointer carries an ownership tag; no owning raw pointer, no mutable global/static state.
- PolyhedralBoundedSolid and the other graphs are arenas with typed indices; Euler and boolean operators work on indices with identical golden results.
- The ownership map expresses every class in safe Rust terms without `unsafe`.
- Performance is measured, tabulated, and not regressed beyond explained noise.

## Appendix A — Exhaustive list of public attributes (C++ port, `cpp/base/src/main`)

Generated by static scan of the 1,370 headers on 2026-12-25. Line numbers refer to that revision; the agent must re-run the scan at Phase 0 and treat any difference as the new baseline. Disposition is the recommended treatment from section 1.

### `StreamTokenizer` (class) — `cpp/base/src/main/java/io/StreamTokenizer.h`

| Line | Attribute | Disposition |
|---|---|---|
| 31 | `int ttype;` | encapsulate |
| 32 | `double nval;` | encapsulate |
| 33 | `java::String sval;` | encapsulate |

### `System` (class) — `cpp/base/src/main/java/lang/System.h`

| Line | Attribute | Disposition |
|---|---|---|
| 11 | `static java::PrintStream out;` | encapsulate |
| 12 | `static java::PrintStream err;` | encapsulate |

### `_HashMapEntry` (class) — `cpp/base/src/main/java/util/_HashMapEntry.h`

| Line | Attribute | Disposition |
|---|---|---|
| 10 | `K key;` | encapsulate |
| 11 | `V value;` | encapsulate |
| 12 | `_HashMapEntry *next;` | encapsulate + ownership tag |

### `_TreeMapEntry` (class) — `cpp/base/src/main/java/util/_TreeMapEntry.h`

| Line | Attribute | Disposition |
|---|---|---|
| 10 | `K key;` | encapsulate |
| 11 | `V value;` | encapsulate |

### `_FutureState` (class) — `cpp/base/src/main/java/util/concurrent/Future.h`

| Line | Attribute | Disposition |
|---|---|---|
| 18 | `pthread_mutex_t mutex;` | encapsulate |
| 19 | `pthread_cond_t cond;` | encapsulate |
| 20 | `bool done;` | encapsulate |
| 21 | `bool failed;` | encapsulate |
| 22 | `java::String errorMessage;` | encapsulate |
| 23 | `T value;` | encapsulate |

### `_CompiledExpression` (class) — `cpp/base/src/main/java/util/regex/Matcher.h`

| Line | Attribute | Disposition |
|---|---|---|
| 22 | `regex_t expression;` | encapsulate |
| 24 | `java::ArrayList<int> posixGroupOfJavaGroup;` | encapsulate |

### `Transformer` (class) — `cpp/base/src/main/javax/xml/transform/Transformer.h`

| Line | Attribute | Disposition |
|---|---|---|
| 41 | `const java::File& file) const;` | encapsulate |

### `Entity` (class) — `cpp/base/src/main/vsdk/toolkit/common/Entity.h`

| Line | Attribute | Disposition |
|---|---|---|
| 82 | `const java::String &name) const;` | encapsulate |

### `EntityControlAccessor` (class) — `cpp/base/src/main/vsdk/toolkit/common/EntityControlAccessor.h`

| Line | Attribute | Disposition |
|---|---|---|
| 29 | `java::String &outText) const = 0;` | encapsulate |
| 36 | `const java::String &text) const = 0;` | encapsulate |

### `ToneMappingContext` (class) — `cpp/base/src/main/vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h`

| Line | Attribute | Disposition |
|---|---|---|
| 15 | `double brightnessAdjust;` | scratch record |
| 16 | `double powBrightnessAdjust;` | scratch record |
| 19 | `ToneMapAdaptationMethod staticAdaptationMethod;` | scratch record |
| 20 | `double realWorldAdaptionLuminance;` | scratch record |
| 21 | `double referenceLuminance;` | scratch record |
| 22 | `double maximumDisplayLuminance;` | scratch record |
| 23 | `double maximumDisplayContrast;` | scratch record |
| 26 | `ColorRgb gamma;` | scratch record |

### `CommandLineChoice` (class) — `cpp/base/src/main/vsdk/toolkit/common/commandLineOptions/CommandLineChoice.h`

| Line | Attribute | Disposition |
|---|---|---|
| 7 | `const char *name;` | encapsulate + ownership tag |
| 8 | `int value;` | encapsulate |
| 9 | `const char *description;` | encapsulate + ownership tag |

### `BalancedKDTreeNode` (class) — `cpp/base/src/main/vsdk/toolkit/common/dataStructures/BalancedKDTreeNode.h`

| Line | Attribute | Disposition |
|---|---|---|
| 9 | `T *data;` | encapsulate + ownership tag |
| 10 | `int flags;` | encapsulate |

### `KDQuery` (class) — `cpp/base/src/main/vsdk/toolkit/common/dataStructures/KDQuery.h`

| Line | Attribute | Disposition |
|---|---|---|
| 7 | `const double *point;` | encapsulate + ownership tag |
| 8 | `int wantedN;` | encapsulate |
| 9 | `int foundN;` | encapsulate |
| 10 | `bool notFilled;` | encapsulate |
| 11 | `T **results;` | encapsulate + ownership tag |
| 12 | `double *distances;` | encapsulate + ownership tag |
| 13 | `double maximumDistance;` | encapsulate |
| 14 | `double sqrRadius;` | encapsulate |
| 15 | `short excludeFlags;` | encapsulate |

### `KDTree` (class) — `cpp/base/src/main/vsdk/toolkit/common/dataStructures/KDTree.h`

| Line | Attribute | Disposition |
|---|---|---|
| 58 | `double radius = KD_MAX_RADIUS, short excludeFlags = 0);` | encapsulate |

### `KDTreeNode` (class) — `cpp/base/src/main/vsdk/toolkit/common/dataStructures/KDTreeNode.h`

| Line | Attribute | Disposition |
|---|---|---|
| 7 | `KDTreeNode<T> *loson;` | encapsulate + ownership tag |
| 8 | `KDTreeNode<T> *hison;` | encapsulate + ownership tag |
| 9 | `int flags;` | encapsulate |
| 10 | `T *data;` | encapsulate + ownership tag |

### `Complex` (class) — `cpp/base/src/main/vsdk/toolkit/common/linealAlgebra/Complex.h`

| Line | Attribute | Disposition |
|---|---|---|
| 7 | `double r;` | encapsulate |
| 8 | `double i;` | encapsulate |

### `Vector2Dd` (class) — `cpp/base/src/main/vsdk/toolkit/common/linealAlgebra/Vector2Dd.h`

| Line | Attribute | Disposition |
|---|---|---|
| 13 | `double x;` | encapsulate |
| 14 | `double y;` | encapsulate |

### `Block` (struct) — `cpp/base/src/main/vsdk/toolkit/common/memoryManagement/MemoryPool.h`

| Line | Attribute | Disposition |
|---|---|---|
| 9 | `char *buffer;` | encapsulate + ownership tag |
| 10 | `long int capacityElements;` | encapsulate |
| 11 | `long int usedElements;` | encapsulate |
| 12 | `Block *prev;` | encapsulate + ownership tag |
| 13 | `Block *next;` | encapsulate + ownership tag |

### `SolidTextureStatistics` (class) — `cpp/base/src/main/vsdk/toolkit/common/statistics/SolidTextureStatistics.h`

| Line | Attribute | Disposition |
|---|---|---|
| 8 | `long callsToNoise = 0;` | encapsulate |
| 9 | `long callsToDNoise = 0;` | encapsulate |

### `Geometry` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/Geometry.h`

| Line | Attribute | Disposition |
|---|---|---|
| 39 | `RaySolidClassification& result) const;` | encapsulate |
| 43 | `RayBoundary* boundary = nullptr) const;` | encapsulate + ownership tag |
| 56 | `RayQueryWorkspace* workspace) const;` | encapsulate + ownership tag |

### `AabbBinHierarchy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBinHierarchy.h`

| Line | Attribute | Disposition |
|---|---|---|
| 31 | `int *outIds, int capacity) const;` | encapsulate + ownership tag |

### `BinnedSahHierarchy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h`

| Line | Attribute | Disposition |
|---|---|---|
| 60 | `int maximumLeafSize = DEFAULT_MAXIMUM_LEAF_SIZE);` | encapsulate |
| 67 | `double &inOutBestT) const;` | encapsulate |
| 72 | `int level) const;` | encapsulate |
| 76 | `double &inOutBestT, long int &nodeVisits, long int &entryTests) const;` | encapsulate |
| 81 | `BinnedSahTraversalWorkspace *workspace, int level) const;` | encapsulate + ownership tag |

### `RaySlab` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h`

| Line | Attribute | Disposition |
|---|---|---|
| 99 | `double origin[3];` | encapsulate |
| 100 | `double inverse[3];` | encapsulate |
| 101 | `bool parallel[3];` | encapsulate |

### `BinnedSahInstanceHierarchy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahInstanceHierarchy.h`

| Line | Attribute | Disposition |
|---|---|---|
| 47 | `int maximumLeafSize = DEFAULT_MAXIMUM_LEAF_SIZE);` | encapsulate |
| 51 | `double &inOutBestT) const;` | encapsulate |
| 55 | `double &inOutBestT, BinnedSahTraversalWorkspace *workspace) const;` | encapsulate + ownership tag |

### `BinnedSahTriangleHierarchy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchy.h`

| Line | Attribute | Disposition |
|---|---|---|
| 24 | `const java::ArrayList<int> &indexes) override;` | encapsulate |
| 29 | `RayQueryWorkspace *workspace) const override;` | encapsulate + ownership tag |

### `GridTriangleHierarchy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/GridTriangleHierarchy.h`

| Line | Attribute | Disposition |
|---|---|---|
| 32 | `const java::ArrayList<int> &indexes) override;` | encapsulate |
| 37 | `RayQueryWorkspace *workspace) const override;` | encapsulate + ownership tag |

### `TriangleAccelerationStructure` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h`

| Line | Attribute | Disposition |
|---|---|---|
| 43 | `double &outT, double &outU, double &outV, int &outTriangle) const;` | encapsulate |
| 50 | `RayQueryWorkspace *workspace) const = 0;` | encapsulate + ownership tag |

### `PolylineSet` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/curve/PolylineSet.h`

| Line | Attribute | Disposition |
|---|---|---|
| 57 | `const RayCrossingQuery& query, RayCrossingSink& sink) const override;` | encapsulate |
| 60 | `RayBoundary* boundary = nullptr) const override;` | encapsulate + ownership tag |
| 62 | `const RayBoundary& boundary, RayHit* hit) const override;` | encapsulate + ownership tag |

### `PlanarFace` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/element/PlanarFace.h`

| Line | Attribute | Disposition |
|---|---|---|
| 131 | `RayHit *hit) const;` | encapsulate + ownership tag |

### `PlanarFaceTable` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/element/PlanarFaceTable.h`

| Line | Attribute | Disposition |
|---|---|---|
| 50 | `PlanarFace::RayHit *hit) const;` | SoA column (table) |

### `RayBoundary` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/element/RayBoundary.h`

| Line | Attribute | Disposition |
|---|---|---|
| 10 | `double t;` | encapsulate |
| 11 | `const Geometry* geometry;` | encapsulate + ownership tag |
| 12 | `bool normalReversed;` | encapsulate |
| 14 | `long surfaceIndex;` | encapsulate |
| 31 | `long surfaceIndex = -1);` | encapsulate |

### `RayCrossing` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/element/RayCrossing.h`

| Line | Attribute | Disposition |
|---|---|---|
| 15 | `Kind kind;` | encapsulate |
| 16 | `const SceneSolid* body;` | encapsulate + ownership tag |
| 17 | `Material* material;` | encapsulate + ownership tag |

### `RayCrossingQuery` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h`

| Line | Attribute | Disposition |
|---|---|---|
| 9 | `double minT;` | encapsulate |
| 10 | `double maxT;` | encapsulate |
| 11 | `double minimumChordSquared;` | encapsulate |
| 13 | `double minimumExteriorApproach;` | encapsulate |
| 16 | `double minimumExteriorApproach = java::Double::NEGATIVE_INFINITY);` | encapsulate |

### `RayHit` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/element/RayHit.h`

| Line | Attribute | Disposition |
|---|---|---|
| 18 | `Vector3Dd point;` | encapsulate |
| 19 | `Vector3Dd normal;` | encapsulate |
| 20 | `Vector3Dd tangent;` | encapsulate |
| 24 | `double u;` | encapsulate |
| 25 | `double v;` | encapsulate |
| 30 | `Vector3Dd objectPoint;` | encapsulate |

### `RayInstanceStep` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/element/RayInstanceStep.h`

| Line | Attribute | Disposition |
|---|---|---|
| 10 | `const Entity* instance;` | encapsulate + ownership tag |
| 11 | `Matrix4x4d childToParent;` | encapsulate |
| 12 | `Matrix4x4d parentToChild;` | encapsulate |

### `RaySolidClassification` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/element/RaySolidClassification.h`

| Line | Attribute | Disposition |
|---|---|---|
| 13 | `java::ArrayList<RaySolidBoundary> boundaries;` | encapsulate |
| 14 | `java::ArrayList<bool> insideSegments;` | encapsulate |

### `_DoubleLinkedListNode` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_DoubleLinkedListNode.h`

| Line | Attribute | Disposition |
|---|---|---|
| 7 | `E data;` | encapsulate |
| 8 | `_DoubleLinkedListNode<E>* next;` | encapsulate + ownership tag |
| 9 | `_DoubleLinkedListNode<E>* previous;` | encapsulate + ownership tag |
| 10 | `bool isHead;` | encapsulate |

### `_Polygon2DContourWA` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_Polygon2DContourWA.h`

| Line | Attribute | Disposition |
|---|---|---|
| 8 | `_CircularDoubleLinkedList<_VertexNode2D> vertices;` | encapsulate |
| 9 | `bool isClipped;` | encapsulate |
| 10 | `bool isHole;` | encapsulate |

### `_Polygon2DWA` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_Polygon2DWA.h`

| Line | Attribute | Disposition |
|---|---|---|
| 10 | `java::ArrayList<_Polygon2DContourWA*> loops;` | encapsulate + ownership tag |

### `_VertexNode2D` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_VertexNode2D.h`

| Line | Attribute | Disposition |
|---|---|---|
| 9 | `double x;` | encapsulate |
| 10 | `double y;` | encapsulate |
| 11 | `ColorRgb color;` | encapsulate |
| 12 | `unsigned char flags;` | encapsulate |
| 13 | `_DoubleLinkedListNode<_VertexNode2D>* pairNode;` | encapsulate + ownership tag |

### `PolygonTriangulator` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.h`

| Line | Attribute | Disposition |
|---|---|---|
| 19 | `const TriangulationConstraints& constraints) const = 0;` | encapsulate |

### `_BoundaryEdge` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h`

| Line | Attribute | Disposition |
|---|---|---|
| 20 | `Vector2Dd start;` | encapsulate |
| 21 | `Vector2Dd end;` | encapsulate |

### `_ConstrainedMeshTriangulator` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMeshTriangulator.h`

| Line | Attribute | Disposition |
|---|---|---|
| 17 | `const TriangulationConstraints& constraints) const override;` | encapsulate |

### `_PlanarPointKey` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_PlanarPointKey.h`

| Line | Attribute | Disposition |
|---|---|---|
| 7 | `double x;` | encapsulate |
| 8 | `double y;` | encapsulate |

### `PositionedEdge` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedDelaunayTriangulation2.h`

| Line | Attribute | Disposition |
|---|---|---|
| 207 | `Edge edge;` | encapsulate |
| 208 | `Point first;` | encapsulate |
| 209 | `Point second;` | encapsulate |

### `Subconstraint` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedTriangulationPlus2.h`

| Line | Attribute | Disposition |
|---|---|---|
| 39 | `double firstX;` | encapsulate |
| 40 | `double firstY;` | encapsulate |
| 41 | `double secondX;` | encapsulate |
| 42 | `double secondY;` | encapsulate |

### `_ContourData` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_ContourData.h`

| Line | Attribute | Disposition |
|---|---|---|
| 9 | `java::ArrayList<_IndexedVertex> vertices;` | encapsulate |
| 10 | `java::ArrayList<int> childContours;` | encapsulate |
| 11 | `double signedArea;` | encapsulate |
| 12 | `int parentContour;` | encapsulate |
| 13 | `int depth;` | encapsulate |

### `_IndexedVertex` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_IndexedVertex.h`

| Line | Attribute | Disposition |
|---|---|---|
| 7 | `double x;` | encapsulate |
| 8 | `double y;` | encapsulate |
| 9 | `int originalIndex;` | encapsulate |

### `SplitSubsegment` (struct) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelBase.h`

| Line | Attribute | Disposition |
|---|---|---|
| 162 | `VertexHandle startVertex, endVertex;` | encapsulate |
| 163 | `bool isLeftInDomain, isRightInDomain;` | encapsulate |

### `EncroachingVertex` (struct) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_EncroachedSubsegmentsLevelBase.h`

| Line | Attribute | Disposition |
|---|---|---|
| 429 | `VertexHandle vertex;` | encapsulate |
| 430 | `double squaredDistance;` | encapsulate |

### `Cluster` (struct) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_SubsegmentClusters.h`

| Line | Attribute | Disposition |
|---|---|---|
| 66 | `bool reduced ;` | encapsulate |
| 69 | `_HandlePair<VertexHandle, VertexHandle> smallestAngle;` | encapsulate |
| 72 | `double squaredRmin;` | encapsulate |
| 73 | `double minimumSquaredLength;` | encapsulate |
| 80 | `java::ArrayList<Member> members;` | encapsulate |

### `Member` (struct) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_SubsegmentClusters.h`

| Line | Attribute | Disposition |
|---|---|---|
| 77 | `VertexHandle vertex;` | encapsulate |
| 78 | `bool reduced;` | encapsulate |

### `Zone` (struct) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/mesherLevel/_TriangulationMesherLevelTraits2.h`

| Line | Attribute | Disposition |
|---|---|---|
| 39 | `typename Tr::LocateType locateType;` | encapsulate |
| 40 | `FaceHandle locatedFace;` | encapsulate |
| 41 | `int locatedIndex;` | encapsulate |
| 42 | `FaceHandle parentFace;` | encapsulate |
| 45 | `Faces faces;` | encapsulate |
| 46 | `Edges boundaryEdges;` | encapsulate |
| 47 | `Edges edgesToFlip;` | encapsulate |

### `_PlanarBox` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarBox.h`

| Line | Attribute | Disposition |
|---|---|---|
| 12 | `double xMin;` | encapsulate |
| 13 | `double yMin;` | encapsulate |
| 14 | `double xMax;` | encapsulate |
| 15 | `double yMax;` | encapsulate |

### `_PlanarLine` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarLine.h`

| Line | Attribute | Disposition |
|---|---|---|
| 24 | `double xCoefficient;` | encapsulate |
| 25 | `double yCoefficient;` | encapsulate |
| 26 | `double constantCoefficient;` | encapsulate |

### `_PlanarSegment` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarSegment.h`

| Line | Attribute | Disposition |
|---|---|---|
| 9 | `Vector2Dd source;` | encapsulate |
| 10 | `Vector2Dd target;` | encapsulate |

### `_PlanarTriangle` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarTriangle.h`

| Line | Attribute | Disposition |
|---|---|---|
| 9 | `Vector2Dd corners[3];` | encapsulate |

### `Block` (struct) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_CompactContainer.h`

| Line | Attribute | Disposition |
|---|---|---|
| 178 | `T* items;` | encapsulate + ownership tag |
| 179 | `long size;` | encapsulate |

### `OptimizedTriangulator` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/OptimizedTriangulator.h`

| Line | Attribute | Disposition |
|---|---|---|
| 22 | `int lloydIterations = DEFAULT_LLOYD_ITERATIONS);` | encapsulate |

### `Move` (struct) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_LloydIteration.h`

| Line | Attribute | Disposition |
|---|---|---|
| 51 | `VertexHandle vertex;` | encapsulate |
| 52 | `Point2 position;` | encapsulate |

### `Entry` (struct) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_BadTriangleQueue.h`

| Line | Attribute | Disposition |
|---|---|---|
| 91 | `FaceHandle face;` | encapsulate |
| 92 | `Quality quality;` | encapsulate |
| 93 | `Node* positionNode;` | encapsulate + ownership tag |
| 94 | `Node* qualityNode;` | encapsulate + ownership tag |

### `Node` (struct) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_Treap.h`

| Line | Attribute | Disposition |
|---|---|---|
| 16 | `T value;` | encapsulate |
| 17 | `int priority;` | encapsulate |
| 18 | `Node* parent;` | encapsulate + ownership tag |
| 19 | `Node* left;` | encapsulate + ownership tag |
| 20 | `Node* right;` | encapsulate + ownership tag |

### `EarClippingTriangulator` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/earClipping/EarClippingTriangulator.h`

| Line | Attribute | Disposition |
|---|---|---|
| 17 | `const TriangulationConstraints &constraints) const override;` | encapsulate |
| 22 | `int &triangleCount) const;` | encapsulate |

### `MonotoneDecompositionTriangulator` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.h`

| Line | Attribute | Disposition |
|---|---|---|
| 21 | `const TriangulationConstraints &constraints) const override;` | encapsulate |
| 25 | `int &triangleCount) const;` | encapsulate |

### `_Construct` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.h`

| Line | Attribute | Disposition |
|---|---|---|
| 31 | `static int nextQueryNodeIndex;` | encapsulate |
| 32 | `static int nextTrapezoidIndex;` | encapsulate |
| 33 | `static java::ArrayList<_TriangulationTrapezoidQueryNode *> queryNodes;` | encapsulate + ownership tag |
| 34 | `static java::ArrayList<_TriangulationTrapezoid *> trapezoids;` | encapsulate + ownership tag |
| 35 | `static java::ArrayList<_TriangulationSegment> segments;` | encapsulate |

### `_MonotoneChainNode` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_MonotoneChainNode.h`

| Line | Attribute | Disposition |
|---|---|---|
| 6 | `int vertexIndex;` | encapsulate |
| 7 | `int nextNodeIndex;` | encapsulate |
| 8 | `int previousNodeIndex;` | encapsulate |
| 9 | `bool isMarked;` | encapsulate |

### `_TriangulationSegment` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_TriangulationSegment.h`

| Line | Attribute | Disposition |
|---|---|---|
| 8 | `Vector2Dd startPoint;` | encapsulate |
| 9 | `Vector2Dd endPoint;` | encapsulate |
| 10 | `bool hasBeenInserted;` | encapsulate |
| 11 | `_TriangulationTrapezoidQueryNode *startPointQueryNode;` | encapsulate + ownership tag |
| 12 | `_TriangulationTrapezoidQueryNode *endPointQueryNode;` | encapsulate + ownership tag |
| 13 | `int nextSegmentIndex;` | encapsulate |
| 14 | `int previousSegmentIndex;` | encapsulate |

### `_TriangulationTrapezoid` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_TriangulationTrapezoid.h`

| Line | Attribute | Disposition |
|---|---|---|
| 13 | `int leftSegmentIndex;` | encapsulate |
| 14 | `int rightSegmentIndex;` | encapsulate |
| 15 | `Vector2Dd upperPoint;` | encapsulate |
| 16 | `Vector2Dd lowerPoint;` | encapsulate |
| 17 | `int upperLeftTrapezoidIndex;` | encapsulate |
| 18 | `int upperRightTrapezoidIndex;` | encapsulate |
| 19 | `int lowerLeftTrapezoidIndex;` | encapsulate |
| 20 | `int lowerRightTrapezoidIndex;` | encapsulate |
| 21 | `_TriangulationTrapezoidQueryNode *sinkNode;` | encapsulate + ownership tag |
| 22 | `int savedUpperNeighborIndex;` | encapsulate |
| 23 | `int savedUpperNeighborSide;` | encapsulate |
| 24 | `int status;` | encapsulate |

### `_TriangulationTrapezoidQueryNode` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_TriangulationTrapezoidQueryNode.h`

| Line | Attribute | Disposition |
|---|---|---|
| 9 | `int queryNodeType;` | encapsulate |
| 10 | `int segmentIndex;` | encapsulate |
| 11 | `Vector2Dd splitPoint;` | encapsulate |
| 12 | `int trapezoidIndex;` | encapsulate |
| 13 | `_TriangulationTrapezoidQueryNode *parent;` | encapsulate + ownership tag |
| 14 | `_TriangulationTrapezoidQueryNode *leftChild;` | encapsulate + ownership tag |
| 15 | `_TriangulationTrapezoidQueryNode *rightChild;` | encapsulate + ownership tag |

### `_VertexChain` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_VertexChain.h`

| Line | Attribute | Disposition |
|---|---|---|
| 9 | `Vector2Dd point;` | encapsulate |
| 10 | `int adjacentVertexIndices[SLOT_COUNT];` | encapsulate |
| 11 | `int chainNodeIndicesByAdjacency[SLOT_COUNT];` | encapsulate |
| 12 | `int adjacencySlotCount;` | encapsulate |

### `PolyhedralBoundedSolidModeler` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h`

| Line | Attribute | Disposition |
|---|---|---|
| 49 | `bool doStrictValidation = true);` | arena index (graph node) |

### `_PolyhedralBoundedSolidSetOperator` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperator.h`

| Line | Attribute | Disposition |
|---|---|---|
| 54 | `bool doStrictValidation = true);` | arena index (graph node) |

### `_SetOperationContext` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationContext.h`

| Line | Attribute | Disposition |
|---|---|---|
| 20 | `double reachFactor;` | arena index (graph node) |
| 23 | `java::ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex> sonvv;` | arena index (graph node) |
| 26 | `java::ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> sonva;` | arena index (graph node) |
| 29 | `java::ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> sonvb;` | arena index (graph node) |
| 32 | `java::ArrayList<_PolyhedralBoundedSolidEdge*> sonea;` | arena index (graph node) |
| 35 | `java::ArrayList<_PolyhedralBoundedSolidEdge*> soneb;` | arena index (graph node) |
| 38 | `java::ArrayList<_PolyhedralBoundedSolidFace*> sonfa;` | arena index (graph node) |
| 41 | `java::ArrayList<_PolyhedralBoundedSolidFace*> sonfb;` | arena index (graph node) |
| 44 | `java::ArrayList<_SetOperationCurveRay*> rays;` | arena index (graph node) |
| 47 | `java::HashMap<_PolyhedralBoundedSolidVertex*, bool> insideByVertex;` | arena index (graph node) |

### `_Contact` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNeighborhoodClassifier.h`

| Line | Attribute | Disposition |
|---|---|---|
| 49 | `_SetOperationNeighborhood* side[2];` | arena index (graph node) |
| 50 | `_PolyhedralBoundedSolidVertex* vertex[2];` | arena index (graph node) |
| 51 | `_PolyhedralBoundedSolidFace* face;` | arena index (graph node) |
| 52 | `java::ArrayList<_SetOperationCurveRay*> around[2];` | arena index (graph node) |
| 55 | `java::ArrayList<_PolyhedralBoundedSolidFace*> coplanarOfA;` | arena index (graph node) |
| 56 | `java::ArrayList<_PolyhedralBoundedSolidFace*> coplanarOfB;` | arena index (graph node) |

### `_Token` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNeighborhoodClassifier.h`

| Line | Attribute | Disposition |
|---|---|---|
| 73 | `_PolyhedralBoundedSolidHalfEdge* halfEdge;` | arena index (graph node) |
| 74 | `_SetOperationCurveRay* ray;` | arena index (graph node) |

### `_PolyhedralBoundedSolidSetOperatorVertexFace` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexFace.h`

| Line | Attribute | Disposition |
|---|---|---|
| 16 | `_PolyhedralBoundedSolidVertex* v;` | arena index (graph node) |
| 17 | `_PolyhedralBoundedSolidFace* f;` | arena index (graph node) |

### `_PolyhedralBoundedSolidSetOperatorVertexVertex` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexVertex.h`

| Line | Attribute | Disposition |
|---|---|---|
| 15 | `_PolyhedralBoundedSolidVertex* va;` | arena index (graph node) |
| 16 | `_PolyhedralBoundedSolidVertex* vb;` | arena index (graph node) |

### `_SetOperationCurveRay` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_SetOperationCurveRay.h`

| Line | Attribute | Disposition |
|---|---|---|
| 28 | `Vector3Dd position;` | arena index (graph node) |
| 29 | `Vector3Dd direction;` | arena index (graph node) |
| 32 | `int place[2];` | arena index (graph node) |
| 33 | `bool alongSpoke[2];` | arena index (graph node) |
| 36 | `double angle[2];` | arena index (graph node) |
| 39 | `bool insideBefore[2];` | arena index (graph node) |
| 40 | `bool insideAfter[2];` | arena index (graph node) |
| 43 | `int segmentKind;` | arena index (graph node) |
| 44 | `int segmentId1;` | arena index (graph node) |
| 45 | `int segmentId2;` | arena index (graph node) |
| 48 | `_PolyhedralBoundedSolidHalfEdge* end[2];` | arena index (graph node) |
| 51 | `_PolyhedralBoundedSolidFace* face[2];` | arena index (graph node) |

### `_SetOperationNeighborhood` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_SetOperationNeighborhood.h`

| Line | Attribute | Disposition |
|---|---|---|
| 24 | `Vector3Dd position;` | arena index (graph node) |
| 27 | `_PolyhedralBoundedSolidFace* face;` | arena index (graph node) |
| 30 | `java::ArrayList<_PolyhedralBoundedSolidHalfEdge*> spokes;` | arena index (graph node) |
| 33 | `java::ArrayList<Vector3Dd> spokeVectors;` | arena index (graph node) |
| 36 | `java::ArrayList<Vector3Dd> normals;` | arena index (graph node) |

### `_PolyhedralBoundedSolidSplitterNullEdge` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/slicing/_PolyhedralBoundedSolidSplitter.h`

| Line | Attribute | Disposition |
|---|---|---|
| 36 | `_PolyhedralBoundedSolidEdge* e;` | arena index (graph node) |

### `PointCloud` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/point/PointCloud.h`

| Line | Attribute | Disposition |
|---|---|---|
| 42 | `const RayCrossingQuery& query, RayCrossingSink& sink) const override;` | encapsulate |
| 45 | `RayBoundary* boundary = nullptr) const override;` | encapsulate + ownership tag |
| 47 | `const RayBoundary& boundary, RayHit* hit) const override;` | encapsulate + ownership tag |

### `BinnedSahSpatialIndex` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex.h`

| Line | Attribute | Disposition |
|---|---|---|
| 23 | `ArrayAllocator *inArrayAllocator = nullptr);` | encapsulate + ownership tag |
| 35 | `SpatialIndexWorkspace &workspace) const final;` | encapsulate |
| 45 | `SpatialIndexWorkspace &workspace) const;` | encapsulate |
| 55 | `SpatialIndexWorkspace &workspace) const;` | encapsulate |

### `GridSpatialIndex` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndex.h`

| Line | Attribute | Disposition |
|---|---|---|
| 79 | `ArrayAllocator *inArrayAllocator = nullptr);` | encapsulate + ownership tag |
| 99 | `SpatialIndexWorkspace &workspace) const final;` | encapsulate |
| 109 | `SpatialIndexWorkspace &workspace) const;` | encapsulate |

### `LinearSpatialIndex` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/spatialIndex/LinearSpatialIndex.h`

| Line | Attribute | Disposition |
|---|---|---|
| 23 | `SpatialIndexWorkspace &workspace) const final;` | encapsulate |

### `SpatialIndex` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndex.h`

| Line | Attribute | Disposition |
|---|---|---|
| 27 | `SpatialIndexWorkspace &workspace) const = 0;` | encapsulate |

### `InfinitePlane` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/InfinitePlane.h`

| Line | Attribute | Disposition |
|---|---|---|
| 32 | `RayCrossingSink& sink) const override;` | encapsulate |
| 35 | `RayHit* result, RayBoundary* boundary = nullptr) const override;` | encapsulate + ownership tag |

### `_AnimationInfo` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/Md2Mesh.h`

| Line | Attribute | Disposition |
|---|---|---|
| 11 | `java::String name;` | encapsulate |
| 12 | `short start;` | encapsulate |
| 13 | `short end;` | encapsulate |

### `Md2Mesh` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/Md2Mesh.h`

| Line | Attribute | Disposition |
|---|---|---|
| 21 | `int ident;` | encapsulate |
| 22 | `int version;` | encapsulate |
| 23 | `int skinWidth;` | encapsulate |
| 24 | `int skinHeight;` | encapsulate |
| 25 | `int frameSize;` | encapsulate |
| 26 | `int numSkins;` | encapsulate |
| 27 | `int numVertices;` | encapsulate |
| 28 | `int numTexCoords;` | encapsulate |
| 29 | `int numTriangles;` | encapsulate |
| 30 | `int numGlCommands;` | encapsulate |
| 31 | `int numFrames;` | encapsulate |
| 32 | `int offsetSkins;` | encapsulate |
| 33 | `int offsetTexCoords;` | encapsulate |
| 34 | `int offsetTriangles;` | encapsulate |
| 35 | `int offsetFrames;` | encapsulate |
| 36 | `int offsetGlCommands;` | encapsulate |
| 37 | `int offsetEnd;` | encapsulate |
| 39 | `java::ArrayList<java::String> skinNames;` | encapsulate |
| 40 | `java::ArrayList<Image*> skins;` | encapsulate + ownership tag |
| 41 | `java::ArrayList<java::String> frameNames;` | encapsulate |
| 42 | `java::ArrayList< java::ArrayList<float> > frameVertices;` | encapsulate |
| 43 | `java::ArrayList< java::ArrayList<short> > frameNormalIndices;` | encapsulate |
| 44 | `java::ArrayList< java::ArrayList<float> > glCmdTexCoordsStrip;` | encapsulate |
| 45 | `java::ArrayList< java::ArrayList<int> > glCmdVertIndexStrip;` | encapsulate |
| 46 | `java::ArrayList< java::ArrayList<float> > glCmdTexCoordsFan;` | encapsulate |
| 47 | `java::ArrayList< java::ArrayList<int> > glCmdVertIndexFan;` | encapsulate |
| 49 | `java::ArrayList<bool> glCmdIsStrip;` | encapsulate |
| 50 | `java::ArrayList<float> texCoords;` | encapsulate |
| 51 | `java::ArrayList< java::ArrayList<int> > triangles;` | encapsulate |

### `_md2Vertex` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/Md2Mesh.h`

| Line | Attribute | Disposition |
|---|---|---|
| 89 | `unsigned char v[3];` | encapsulate |
| 90 | `unsigned char normalIndex;` | encapsulate |

### `_md2TexCoord` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/Md2Mesh.h`

| Line | Attribute | Disposition |
|---|---|---|
| 96 | `short s;` | encapsulate |
| 97 | `short t;` | encapsulate |

### `_md2Triangle` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/Md2Mesh.h`

| Line | Attribute | Disposition |
|---|---|---|
| 103 | `short vertex[3];` | encapsulate |
| 104 | `short st[3];` | encapsulate |

### `_md2Frame` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/Md2Mesh.h`

| Line | Attribute | Disposition |
|---|---|---|
| 110 | `float scale[3];` | encapsulate |
| 111 | `float translate[3];` | encapsulate |
| 112 | `unsigned char name[16];` | encapsulate |
| 113 | `java::ArrayList<_md2Vertex> verts;` | encapsulate |

### `ParametricBiCubicPatch` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.h`

| Line | Attribute | Disposition |
|---|---|---|
| 17 | `Matrix4x4d geometryMatrixX;` | encapsulate |
| 18 | `Matrix4x4d geometryMatrixY;` | encapsulate |
| 19 | `Matrix4x4d geometryMatrixZ;` | encapsulate |
| 25 | `ParametricCurve* contourCurve;` | encapsulate + ownership tag |
| 58 | `int type;` | encapsulate |

### `PolygonMesh` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/PolygonMesh.h`

| Line | Attribute | Disposition |
|---|---|---|
| 97 | `const RayCrossingQuery& query, RayCrossingSink& sink) const override;` | encapsulate |
| 100 | `RayBoundary* boundary = nullptr) const override;` | encapsulate + ownership tag |
| 102 | `const RayBoundary& boundary, RayHit* hit) const override;` | encapsulate + ownership tag |

### `PolygonalSurface` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/PolygonalSurface.h`

| Line | Attribute | Disposition |
|---|---|---|
| 31 | `const RayCrossingQuery& query, RayCrossingSink& sink) const override;` | encapsulate |
| 34 | `RayBoundary* boundary = nullptr) const override;` | encapsulate + ownership tag |
| 36 | `const RayBoundary& boundary, RayHit* hit) const override;` | encapsulate + ownership tag |

### `HitList` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h`

| Line | Attribute | Disposition |
|---|---|---|
| 67 | `int used;` | encapsulate |
| 68 | `int maximum;` | encapsulate |
| 69 | `int count;` | encapsulate |
| 70 | `double* depths;` | encapsulate + ownership tag |
| 71 | `Vector3Dd* points;` | encapsulate + ownership tag |
| 72 | `Vector3Dd* normals;` | encapsulate + ownership tag |
| 73 | `bool orientNormals;` | encapsulate |

### `SubdividedBezierPatch` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h`

| Line | Attribute | Disposition |
|---|---|---|
| 115 | `int alreadyUsed, int maximumHits, double* depths, Vector3Dd* points, Vector3Dd* normals) const;` | encapsulate + ownership tag |
| 120 | `int alreadyUsed, int maximumHits, double* depths, Vector3Dd* points, Vector3Dd* normals) const;` | encapsulate + ownership tag |
| 125 | `RayHit* hit, RayBoundary* boundary = nullptr) const override;` | encapsulate + ownership tag |
| 127 | `RayHit* hit) const override;` | encapsulate + ownership tag |
| 129 | `RayCrossingSink& sink) const override;` | encapsulate |

### `SubdividedBezierPatchNode` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatchNode.h`

| Line | Attribute | Disposition |
|---|---|---|
| 11 | `bool leaf;` | encapsulate |
| 12 | `Vector3Dd center;` | encapsulate |
| 13 | `double radiusSquared;` | encapsulate |
| 14 | `Vector3Dd corners[4];` | encapsulate |
| 15 | `long children[4];` | encapsulate |
| 16 | `int childCount;` | encapsulate |

### `TriangleMesh` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/TriangleMesh.h`

| Line | Attribute | Disposition |
|---|---|---|
| 79 | `RayHit* hit, RayBoundary* boundary = nullptr) const override;` | encapsulate + ownership tag |
| 81 | `RayHit* hit) const override;` | encapsulate + ownership tag |
| 83 | `RayCrossingSink& sink) const override;` | encapsulate |
| 174 | `RayQueryWorkspace* workspace) const override;` | encapsulate + ownership tag |
| 176 | `RayQueryWorkspace* workspace) const;` | encapsulate + ownership tag |

### `TriangleMeshGroup` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h`

| Line | Attribute | Disposition |
|---|---|---|
| 54 | `RayQueryWorkspace* workspace) const override;` | encapsulate + ownership tag |

### `PatchHit` (struct) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/surface/_ParametricBiCubicPatchIntersector.h`

| Line | Attribute | Disposition |
|---|---|---|
| 21 | `double t;` | encapsulate |
| 22 | `double u;` | encapsulate |
| 23 | `double v;` | encapsulate |
| 24 | `double pointX;` | encapsulate |
| 25 | `double pointY;` | encapsulate |
| 26 | `double pointZ;` | encapsulate |
| 27 | `double triangleNx;` | encapsulate |
| 28 | `double triangleNy;` | encapsulate |
| 29 | `double triangleNz;` | encapsulate |

### `AffineEllipsoidDistanceBounds` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistanceBounds.h`

| Line | Attribute | Disposition |
|---|---|---|
| 17 | `GeometryContainment& side, double& lower, double& upper, bool refineInterior=true);` | encapsulate |

### `BlobSolid` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/BlobSolid.h`

| Line | Attribute | Disposition |
|---|---|---|
| 50 | `double minimumDistance, double influenceStart, java::ArrayList<double>& distances) const;` | encapsulate |
| 56 | `const FloatingInterval& z) const override;` | encapsulate |
| 59 | `FloatingInterval& gz) const override;` | encapsulate |
| 61 | `double maximumDistance, java::ArrayList<double>& distances) const override;` | encapsulate |

### `Box` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/Box.h`

| Line | Attribute | Disposition |
|---|---|---|
| 41 | `RayCrossingSink& sink) const override;` | encapsulate |
| 43 | `RayHit* result, RayBoundary* boundary = nullptr) const override;` | encapsulate + ownership tag |
| 46 | `RaySolidClassification& result) const override;` | encapsulate |

### `Cone` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/Cone.h`

| Line | Attribute | Disposition |
|---|---|---|
| 114 | `const RayCrossingQuery& query, RayCrossingSink& sink) const override;` | encapsulate |
| 117 | `RayBoundary* boundary = nullptr) const override;` | encapsulate + ownership tag |
| 119 | `const RayBoundary& boundary, RayHit* hit) const override;` | encapsulate + ownership tag |
| 124 | `RaySolidClassification& result) const override;` | encapsulate |
| 128 | `double distanceTolerance) const override;` | encapsulate |
| 138 | `int circumferenceDivisions, int heightDivisions, bool withCaps = true);` | encapsulate |

### `HeightFieldSolid` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.h`

| Line | Attribute | Disposition |
|---|---|---|
| 112 | `double& depth) const;` | encapsulate |
| 120 | `RaySolidClassification& result) const override;` | encapsulate |
| 122 | `RayCrossingSink& sink) const override;` | encapsulate |
| 124 | `RayHit* hit, RayBoundary* boundary = nullptr) const override;` | encapsulate + ownership tag |
| 126 | `RayHit* hit) const override;` | encapsulate + ownership tag |

### `ImplicitSolid` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/ImplicitSolid.h`

| Line | Attribute | Disposition |
|---|---|---|
| 49 | `const FloatingInterval& y, const FloatingInterval& z) const = 0;` | encapsulate |
| 54 | `FloatingInterval& gz) const;` | encapsulate |
| 59 | `double maximumDistance, java::ArrayList<double>& distances) const = 0;` | encapsulate |
| 67 | `RayHit* hit, RayBoundary* boundary = nullptr) const override;` | encapsulate + ownership tag |
| 69 | `RayHit* hit) const override;` | encapsulate + ownership tag |
| 71 | `RayCrossingSink& sink) const override;` | encapsulate |
| 73 | `RaySolidClassification& result) const override;` | encapsulate |

### `PlanarHalfSpace` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h`

| Line | Attribute | Disposition |
|---|---|---|
| 45 | `RayCrossingSink& sink) const override;` | encapsulate |
| 48 | `RayHit* hit, RayBoundary* boundary = nullptr) const override;` | encapsulate + ownership tag |
| 50 | `RaySolidClassification& result) const override;` | encapsulate |

### `PolynomialSurface` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h`

| Line | Attribute | Disposition |
|---|---|---|
| 59 | `double minimumDistance, double* depths) const;` | encapsulate + ownership tag |
| 64 | `double* result, double cutoff) const;` | encapsulate + ownership tag |
| 66 | `double* result) const;` | encapsulate + ownership tag |
| 74 | `const FloatingInterval& z) const override;` | encapsulate |
| 77 | `FloatingInterval& gz) const override;` | encapsulate |
| 79 | `double maximumDistance, java::ArrayList<double>& distances) const override;` | encapsulate |

### `Interval` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/Prism.h`

| Line | Attribute | Disposition |
|---|---|---|
| 33 | `double start;` | encapsulate |
| 34 | `double end;` | encapsulate |
| 35 | `int startSurface;` | encapsulate |
| 36 | `int endSurface;` | encapsulate |

### `EdgeCrossing` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/Prism.h`

| Line | Attribute | Disposition |
|---|---|---|
| 48 | `double lineParameter;` | encapsulate |
| 49 | `int edge;` | encapsulate |

### `Prism` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/Prism.h`

| Line | Attribute | Disposition |
|---|---|---|
| 120 | `RayHit* outData) const override;` | encapsulate + ownership tag |
| 124 | `const RayCrossingQuery& query, RayCrossingSink& sink) const override;` | encapsulate |
| 127 | `RayBoundary* boundary = nullptr) const override;` | encapsulate + ownership tag |
| 129 | `const RayBoundary& boundary, RayHit* hit) const override;` | encapsulate + ownership tag |
| 134 | `RaySolidClassification& result) const override;` | encapsulate |
| 140 | `double distanceTolerance) const override;` | encapsulate |

### `QuadricSurface` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/QuadricSurface.h`

| Line | Attribute | Disposition |
|---|---|---|
| 92 | `RayHit* hit, RayBoundary* boundary = nullptr) const override;` | encapsulate + ownership tag |
| 94 | `RayHit* hit) const override;` | encapsulate + ownership tag |
| 96 | `RayCrossingSink& sink) const override;` | encapsulate |
| 98 | `RaySolidClassification& result) const override;` | encapsulate |

### `Sphere` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/Sphere.h`

| Line | Attribute | Disposition |
|---|---|---|
| 30 | `const RayCrossingQuery& query, RayCrossingSink& sink) const override;` | encapsulate |
| 33 | `RaySolidClassification& result) const override;` | encapsulate |
| 36 | `RayHit* result, RayBoundary* boundary = nullptr) const override;` | encapsulate + ownership tag |
| 50 | `RayHit* outHit) const;` | encapsulate + ownership tag |

### `Interval` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/Tube.h`

| Line | Attribute | Disposition |
|---|---|---|
| 35 | `double start;` | encapsulate |
| 36 | `double end;` | encapsulate |
| 37 | `int startSurface;` | encapsulate |
| 38 | `int endSurface;` | encapsulate |

### `Tube` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/Tube.h`

| Line | Attribute | Disposition |
|---|---|---|
| 114 | `RayHit* outData) const override;` | encapsulate + ownership tag |
| 117 | `const RayCrossingQuery& query, RayCrossingSink& sink) const override;` | encapsulate |
| 120 | `RayBoundary* boundary = nullptr) const override;` | encapsulate + ownership tag |
| 122 | `const RayBoundary& boundary, RayHit* hit) const override;` | encapsulate + ownership tag |
| 127 | `RaySolidClassification& result) const override;` | encapsulate |
| 132 | `double distanceTolerance) const override;` | encapsulate |
| 147 | `double h, int n, bool withQuadrilaterals = false);` | encapsulate |

### `VoxelFaceHit` (struct) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/VoxelVolume.h`

| Line | Attribute | Disposition |
|---|---|---|
| 36 | `double t;` | encapsulate |
| 38 | `int axis;` | encapsulate |
| 40 | `int side;` | encapsulate |

### `PolyhedralBoundedSolidFaceGeometry` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometry.h`

| Line | Attribute | Disposition |
|---|---|---|
| 64 | `double margin) const;` | arena index (graph node) |
| 68 | `double margin) const;` | arena index (graph node) |

### `_GeometricCollapsedLaminaStrategy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricCollapsedLaminaStrategy.h`

| Line | Attribute | Disposition |
|---|---|---|
| 15 | `java::String* msg) override;` | arena index (graph node) |

### `_GeometricPlanarityStrategy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricPlanarityStrategy.h`

| Line | Attribute | Disposition |
|---|---|---|
| 17 | `java::String* msg) override;` | arena index (graph node) |

### `_GeometricStrictFaceIntersectionsStrategy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricStrictFaceIntersectionsStrategy.h`

| Line | Attribute | Disposition |
|---|---|---|
| 11 | `java::String* msg) override;` | arena index (graph node) |

### `_GeometricStrictLoopsStrategy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricStrictLoopsStrategy.h`

| Line | Attribute | Disposition |
|---|---|---|
| 11 | `java::String* msg) override;` | arena index (graph node) |

### `_TopologicalIntegrityStrategy` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_TopologicalIntegrityStrategy.h`

| Line | Attribute | Disposition |
|---|---|---|
| 11 | `java::String* msg) override;` | arena index (graph node) |

### `_PolyhedralBoundedSolidEdge` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h`

| Line | Attribute | Disposition |
|---|---|---|
| 28 | `_PolyhedralBoundedSolidHalfEdge* rightHalf;` | arena index (graph node) |
| 29 | `_PolyhedralBoundedSolidHalfEdge* leftHalf;` | arena index (graph node) |
| 30 | `int id;` | arena index (graph node) |
| 31 | `ColorRgb debugColor;` | arena index (graph node) |

### `_PolyhedralBoundedSolidFace` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h`

| Line | Attribute | Disposition |
|---|---|---|
| 47 | `int id;` | arena index (graph node) |
| 48 | `PolyhedralBoundedSolid* parentSolid;` | arena index (graph node) |
| 49 | `CircularArrayList<_PolyhedralBoundedSolidLoop*> boundariesList;` | arena index (graph node) |

### `_PolyhedralBoundedSolidHalfEdge` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h`

| Line | Attribute | Disposition |
|---|---|---|
| 32 | `_PolyhedralBoundedSolidLoop* parentLoop;` | arena index (graph node) |
| 33 | `_PolyhedralBoundedSolidEdge* parentEdge;` | arena index (graph node) |
| 34 | `_PolyhedralBoundedSolidVertex* startingVertex;` | arena index (graph node) |
| 35 | `int id;` | arena index (graph node) |

### `_PolyhedralBoundedSolidLoop` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h`

| Line | Attribute | Disposition |
|---|---|---|
| 29 | `_PolyhedralBoundedSolidFace* parentFace;` | arena index (graph node) |
| 30 | `_PolyhedralBoundedSolidHalfEdge* boundaryStartHalfEdge;` | arena index (graph node) |
| 31 | `CircularArrayList<_PolyhedralBoundedSolidHalfEdge*> halfEdgesList;` | arena index (graph node) |

### `_PolyhedralBoundedSolidVertex` (class) — `cpp/base/src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h`

| Line | Attribute | Disposition |
|---|---|---|
| 29 | `int id;` | arena index (graph node) |
| 30 | `Vector3Dd position;` | arena index (graph node) |
| 31 | `_PolyhedralBoundedSolidHalfEdge* emanatingHalfEdge;` | arena index (graph node) |
| 32 | `ColorRgb debugColor;` | arena index (graph node) |

### `AmbientLight` (class) — `cpp/base/src/main/vsdk/toolkit/environment/light/AmbientLight.h`

| Line | Attribute | Disposition |
|---|---|---|
| 13 | `Vector3Dd *directionOut, double *maxShadowDistanceOut) const override;` | encapsulate + ownership tag |

### `DirectionalLight` (class) — `cpp/base/src/main/vsdk/toolkit/environment/light/DirectionalLight.h`

| Line | Attribute | Disposition |
|---|---|---|
| 12 | `Vector3Dd *directionOut, double *maxShadowDistanceOut) const override;` | encapsulate + ownership tag |

### `Light` (class) — `cpp/base/src/main/vsdk/toolkit/environment/light/Light.h`

| Line | Attribute | Disposition |
|---|---|---|
| 37 | `Vector3Dd *directionOut, double *maxShadowDistanceOut) const = 0;` | encapsulate + ownership tag |

### `PointLight` (class) — `cpp/base/src/main/vsdk/toolkit/environment/light/PointLight.h`

| Line | Attribute | Disposition |
|---|---|---|
| 12 | `Vector3Dd *directionOut, double *maxShadowDistanceOut) const override;` | encapsulate + ownership tag |

### `SpotLight` (class) — `cpp/base/src/main/vsdk/toolkit/environment/light/SpotLight.h`

| Line | Attribute | Disposition |
|---|---|---|
| 27 | `Vector3Dd *directionOut, double *maxShadowDistanceOut) const override;` | encapsulate + ownership tag |

### `PhongLobe` (class) — `cpp/base/src/main/vsdk/toolkit/environment/material/PhongLobe.h`

| Line | Attribute | Disposition |
|---|---|---|
| 45 | `double *density) const;` | encapsulate + ownership tag |
| 54 | `double *survival) const;` | encapsulate + ownership tag |
| 63 | `int components) const;` | encapsulate |
| 75 | `double *density) const;` | encapsulate + ownership tag |
| 86 | `double *survival) const;` | encapsulate + ownership tag |

### `PhongMaterial` (class) — `cpp/base/src/main/vsdk/toolkit/environment/material/PhongMaterial.h`

| Line | Attribute | Disposition |
|---|---|---|
| 95 | `int components) const;` | encapsulate |
| 107 | `double *density) const;` | encapsulate + ownership tag |
| 118 | `double *survival) const;` | encapsulate + ownership tag |
| 128 | `ColorRgb *componentValues) const;` | encapsulate + ownership tag |
| 135 | `double *density) const;` | encapsulate + ownership tag |
| 144 | `double *density) const;` | encapsulate + ownership tag |

### `AffineToleranceMap` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/AffineToleranceMap.h`

| Line | Attribute | Disposition |
|---|---|---|
| 15 | `double* childInnerTolerance = nullptr, Vector3Dd* childHalfWidths = nullptr);` | encapsulate + ownership tag |

### `PreparedSimpleScene` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/PreparedSimpleScene.h`

| Line | Attribute | Disposition |
|---|---|---|
| 35 | `SceneIndexMethod indexMethod = SceneIndexMethod::BRUTE_FORCE);` | encapsulate |
| 58 | `RayQueryWorkspace* workspace) const;` | encapsulate + ownership tag |
| 65 | `RayHit* candidateHit, RayQueryWorkspace* workspace, bool recordStatistics) const;` | encapsulate + ownership tag |

### `SceneSolid` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/SceneSolid.h`

| Line | Attribute | Disposition |
|---|---|---|
| 111 | `RayQueryWorkspace* workspace) const;` | encapsulate + ownership tag |
| 114 | `const Ray&, const RayCrossingQuery&, RayCrossingSink&) const;` | encapsulate |
| 121 | `double& distance, double& estimatedError) const;` | encapsulate |
| 125 | `const Vector3Dd& localDirection, GeometryContainment& side, double& lower, double& upper) const;` | encapsulate |
| 129 | `double maxWidth, GeometryContainment& side, double& lower, double& upper) const;` | encapsulate |
| 133 | `RaySolidClassification& result) const;` | encapsulate |

### `SimpleBody` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/SimpleBody.h`

| Line | Attribute | Disposition |
|---|---|---|
| 133 | `RayQueryWorkspace* workspace) const override;` | encapsulate + ownership tag |

### `CsgBody` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/csg/CsgBody.h`

| Line | Attribute | Disposition |
|---|---|---|
| 60 | `RayQueryWorkspace* workspace) const override;` | encapsulate + ownership tag |
| 63 | `RaySolidClassification& result) const override;` | encapsulate |

### `CsgBodyOperand` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h`

| Line | Attribute | Disposition |
|---|---|---|
| 16 | `RaySolidClassification& result) const override;` | encapsulate |

### `CsgOperandView` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/csg/CsgOperandView.h`

| Line | Attribute | Disposition |
|---|---|---|
| 35 | `RaySolidClassification& result) const;` | encapsulate |

### `CsgPointCandidate` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/csg/CsgPointCandidate.h`

| Line | Attribute | Disposition |
|---|---|---|
| 10 | `GeometryContainment result;` | encapsulate |
| 11 | `CsgPointWitness witness;` | encapsulate |
| 12 | `CsgPointProof proof;` | encapsulate |
| 13 | `CsgPointAttribution attribution;` | encapsulate |

### `CsgPointWorkspace` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/csg/CsgPointWorkspace.h`

| Line | Attribute | Disposition |
|---|---|---|
| 14 | `java::ArrayList<const CsgExpression*> path;` | scratch record |
| 15 | `java::ArrayList<GeometryContainment> results;` | scratch record |
| 16 | `java::ArrayList<CsgRayEventReference> events;` | scratch record |
| 18 | `CsgRayWorkspace ray;` | scratch record |

### `CsgRayEventCursor` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/csg/CsgRayEventCursor.h`

| Line | Attribute | Disposition |
|---|---|---|
| 5 | `long int index;` | encapsulate |

### `CsgRayEventReference` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/csg/CsgRayEventReference.h`

| Line | Attribute | Disposition |
|---|---|---|
| 6 | `long int leafIndex;` | encapsulate |
| 7 | `long int boundaryIndex;` | encapsulate |

### `CsgRayPlacement` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/csg/CsgRayPlacement.h`

| Line | Attribute | Disposition |
|---|---|---|
| 8 | `const CsgOperandView* operand;` | encapsulate + ownership tag |
| 9 | `Matrix4x4d childToParent;` | encapsulate |
| 10 | `Matrix4x4d parentToChild;` | encapsulate |

### `CsgRayWorkspace` (class) — `cpp/base/src/main/vsdk/toolkit/environment/scene/csg/CsgRayWorkspace.h`

| Line | Attribute | Disposition |
|---|---|---|
| 13 | `java::ArrayList<const CsgExpression*> path;` | scratch record |
| 14 | `java::ArrayList<CsgRayEventCursor> cursors;` | scratch record |
| 15 | `java::ArrayList<CsgRayEventReference> group;` | scratch record |
| 16 | `java::ArrayList<bool> states;` | scratch record |
| 17 | `java::ArrayList<bool> previous;` | scratch record |
| 18 | `java::ArrayList<bool> trial;` | scratch record |
| 19 | `CsgMembershipCode membership;` | scratch record |

### `HudIcon` (class) — `cpp/base/src/main/vsdk/toolkit/gui/HudIcon.h`

| Line | Attribute | Disposition |
|---|---|---|
| 49 | `const Camera& c) const;` | encapsulate |

### `KeyEvent` (class) — `cpp/base/src/main/vsdk/toolkit/gui/KeyEvent.h`

| Line | Attribute | Disposition |
|---|---|---|
| 156 | `int keycode;` | encapsulate |
| 157 | `char unicodeId;` | encapsulate |
| 158 | `int modifierMask;` | encapsulate |

### `GuiViewerRequestFileWriter` (class) — `cpp/base/src/main/vsdk/toolkit/gui/controllers/GuiViewerRequestFileWriter.h`

| Line | Attribute | Disposition |
|---|---|---|
| 25 | `const java::String& type) override;` | encapsulate |

### `GenericEditor` (class) — `cpp/base/src/main/vsdk/toolkit/gui/editor/GenericEditor.h`

| Line | Attribute | Disposition |
|---|---|---|
| 83 | `java::String &outValue) const;` | encapsulate |

### `FramebufferEvent` (class) — `cpp/base/src/main/vsdk/toolkit/gui/framebuffer/FramebufferEvent.h`

| Line | Attribute | Disposition |
|---|---|---|
| 27 | `Type type;` | encapsulate |
| 28 | `KeyEvent key;` | encapsulate |
| 29 | `MouseEvent mouse;` | encapsulate |
| 30 | `const char *message;` | encapsulate + ownership tag |

### `Item` (class) — `cpp/base/src/main/vsdk/toolkit/gui/framebuffer/FramebufferList.h`

| Line | Attribute | Disposition |
|---|---|---|
| 43 | `java::String text;` | encapsulate |
| 44 | `int indent;` | encapsulate |
| 45 | `long tag;` | encapsulate |
| 46 | `bool selected;` | encapsulate |

### `Entry` (class) — `cpp/base/src/main/vsdk/toolkit/gui/framebuffer/FramebufferMenuBar.h`

| Line | Attribute | Disposition |
|---|---|---|
| 56 | `WidgetMenuElement *element;` | encapsulate + ownership tag |
| 57 | `java::String label;` | encapsulate |
| 58 | `java::String accelerator;` | encapsulate |
| 59 | `char mnemonic;` | encapsulate |
| 60 | `bool submenu;` | encapsulate |
| 61 | `bool separator;` | encapsulate |
| 62 | `bool enabled;` | encapsulate |
| 63 | `bool checkable;` | encapsulate |
| 64 | `bool checked;` | encapsulate |
| 65 | `int x;` | encapsulate |
| 66 | `int y;` | encapsulate |
| 67 | `int width;` | encapsulate |
| 68 | `int height;` | encapsulate |

### `Popup` (class) — `cpp/base/src/main/vsdk/toolkit/gui/framebuffer/FramebufferMenuBar.h`

| Line | Attribute | Disposition |
|---|---|---|
| 73 | `WidgetMenu *menu;` | encapsulate + ownership tag |
| 74 | `java::ArrayList<Entry> entries;` | encapsulate |
| 75 | `int x;` | encapsulate |
| 76 | `int y;` | encapsulate |
| 77 | `int width;` | encapsulate |
| 78 | `int height;` | encapsulate |
| 79 | `int armed;` | encapsulate |
| 80 | `FramebufferSnapshot saved;` | encapsulate |

### `Entry` (class) — `cpp/base/src/main/vsdk/toolkit/gui/framebuffer/FramebufferSidePanel.h`

| Line | Attribute | Disposition |
|---|---|---|
| 67 | `Kind kind;` | encapsulate |
| 68 | `java::String text;` | encapsulate |
| 69 | `long tag;` | encapsulate |
| 70 | `bool expanded;` | encapsulate |
| 71 | `bool shown;` | encapsulate |
| 73 | `int y;` | encapsulate |
| 74 | `int height;` | encapsulate |

### `Tab` (class) — `cpp/base/src/main/vsdk/toolkit/gui/framebuffer/FramebufferSidePanel.h`

| Line | Attribute | Disposition |
|---|---|---|
| 79 | `java::String label;` | encapsulate |
| 80 | `java::ArrayList<Entry *> entries;` | encapsulate + ownership tag |
| 81 | `int x;` | encapsulate |
| 82 | `int y;` | encapsulate |
| 83 | `int width;` | encapsulate |
| 84 | `int height;` | encapsulate |
| 85 | `int scroll;` | encapsulate |

### `FramebufferTheme` (class) — `cpp/base/src/main/vsdk/toolkit/gui/framebuffer/FramebufferTheme.h`

| Line | Attribute | Disposition |
|---|---|---|
| 12 | `uint32_t desktop;` | encapsulate |
| 13 | `uint32_t face;` | encapsulate |
| 14 | `uint32_t light;` | encapsulate |
| 15 | `uint32_t shadow;` | encapsulate |
| 16 | `uint32_t outline;` | encapsulate |
| 17 | `uint32_t activeFace;` | encapsulate |
| 18 | `uint32_t activeLight;` | encapsulate |
| 19 | `uint32_t activeShadow;` | encapsulate |
| 20 | `uint32_t text;` | encapsulate |
| 21 | `uint32_t disabledText;` | encapsulate |
| 22 | `uint32_t armedFace;` | encapsulate |
| 23 | `uint32_t armedText;` | encapsulate |
| 24 | `bool shaded;` | encapsulate |
| 25 | `int shadowThickness;` | encapsulate |

### `Button` (class) — `cpp/base/src/main/vsdk/toolkit/gui/framebuffer/FramebufferToolBar.h`

| Line | Attribute | Disposition |
|---|---|---|
| 37 | `java::String label;` | encapsulate |
| 38 | `int iconWidth;` | encapsulate |
| 39 | `int iconHeight;` | encapsulate |
| 40 | `java::ArrayList<uint32_t> icon;` | encapsulate |
| 42 | `java::ArrayList<uint32_t> shown;` | encapsulate |
| 43 | `int shownWidth;` | encapsulate |
| 44 | `int shownHeight;` | encapsulate |
| 45 | `int x;` | encapsulate |
| 46 | `int y;` | encapsulate |
| 47 | `int width;` | encapsulate |
| 48 | `int height;` | encapsulate |

### `CameraControlGizmo` (class) — `cpp/base/src/main/vsdk/toolkit/gui/gizmo/CameraControlGizmo.h`

| Line | Attribute | Disposition |
|---|---|---|
| 153 | `Matrix4x4d* result) const;` | encapsulate + ownership tag |

### `PlaneSnapshot` (class) — `cpp/base/src/main/vsdk/toolkit/gui/gizmo/InfinitePlaneGizmo.h`

| Line | Attribute | Disposition |
|---|---|---|
| 20 | `InfinitePlane plane;` | encapsulate |
| 21 | `Vector3Dd point;` | encapsulate |
| 22 | `Vector3Dd normal;` | encapsulate |

### `RaySnapshot` (class) — `cpp/base/src/main/vsdk/toolkit/gui/gizmo/RayGizmo.h`

| Line | Attribute | Disposition |
|---|---|---|
| 35 | `double rotationAngleInRadians;` | encapsulate |
| 36 | `java::ArrayList<Ray> rays;` | encapsulate |
| 37 | `java::ArrayList<Intersection*> intersections;` | encapsulate + ownership tag |

### `RollIndicatorMesh` (class) — `cpp/base/src/main/vsdk/toolkit/gui/gizmo/RayGizmo.h`

| Line | Attribute | Disposition |
|---|---|---|
| 114 | `float positions[9];` | encapsulate |
| 116 | `float normals[9];` | encapsulate |
| 118 | `float uvs[6];` | encapsulate |

### `ReferenceFrameGizmo` (class) — `cpp/base/src/main/vsdk/toolkit/gui/gizmo/ReferenceFrameGizmo.h`

| Line | Attribute | Disposition |
|---|---|---|
| 75 | `const Matrix4x4d& cameraRotation) const;` | encapsulate |
| 79 | `Vector3Dd outStrip[4]) const;` | encapsulate |

### `TranslateGizmo` (class) — `cpp/base/src/main/vsdk/toolkit/gui/gizmo/TranslateGizmo.h`

| Line | Attribute | Disposition |
|---|---|---|
| 120 | `Vector3Dd outStrip[4]) const;` | encapsulate |

### `DoomMapLinePicker` (class) — `cpp/base/src/main/vsdk/toolkit/gui/viewer/doom/DoomMapLinePicker.h`

| Line | Attribute | Disposition |
|---|---|---|
| 59 | `DoomMapLinePick* outPick) const;` | encapsulate + ownership tag |
| 63 | `DoomMapLinePick* outPick) const;` | encapsulate + ownership tag |

### `DoomMapVertexPicker` (class) — `cpp/base/src/main/vsdk/toolkit/gui/viewer/doom/DoomMapVertexPicker.h`

| Line | Attribute | Disposition |
|---|---|---|
| 38 | `DoomMapVertexPick* outPick) const;` | encapsulate + ownership tag |

### `Segment` (class) — `cpp/base/src/main/vsdk/toolkit/gui/viewer/md2/Md2ViewerElementPath.h`

| Line | Attribute | Disposition |
|---|---|---|
| 27 | `java::String name;` | encapsulate |
| 28 | `int index;` | encapsulate |

### `Element` (class) — `cpp/base/src/main/vsdk/toolkit/gui/viewer/md2/Md2ViewerElementPath.h`

| Line | Attribute | Disposition |
|---|---|---|
| 38 | `int index;` | encapsulate |
| 39 | `java::ArrayList<Segment> rest;` | encapsulate |

### `ViewportSetInteractionTechniques` (class) — `cpp/base/src/main/vsdk/toolkit/gui/viewport/ViewportSetInteractionTechniques.h`

| Line | Attribute | Disposition |
|---|---|---|
| 56 | `const Viewport* viewport) const;` | encapsulate + ownership tag |

### `WidgetDialog` (class) — `cpp/base/src/main/vsdk/toolkit/gui/widget/WidgetDialog.h`

| Line | Attribute | Disposition |
|---|---|---|
| 52 | `const java::String& action) const;` | encapsulate |

### `FilePersistenceElement` (class) — `cpp/base/src/main/vsdk/toolkit/io/FilePersistenceElement.h`

| Line | Attribute | Disposition |
|---|---|---|
| 156 | `int *bytesRead = nullptr);` | encapsulate + ownership tag |

### `MonitoredPersistenceOpenLabel` (struct) — `cpp/base/src/main/vsdk/toolkit/io/MonitoredPersistenceElement.h`

| Line | Attribute | Disposition |
|---|---|---|
| 9 | `PersistenceLabel *label;` | encapsulate + ownership tag |
| 10 | `PersistenceLabel *inner;` | encapsulate + ownership tag |
| 11 | `long start;` | encapsulate |
| 12 | `MonitoredPersistenceOpenLabel *below;` | encapsulate + ownership tag |

### `PersistenceEvent` (class) — `cpp/base/src/main/vsdk/toolkit/io/PersistenceEvent.h`

| Line | Attribute | Disposition |
|---|---|---|
| 59 | `long long sequence;` | encapsulate |
| 60 | `PersistenceOperation operation;` | encapsulate |
| 61 | `PersistenceDataType dataType;` | encapsulate |
| 62 | `PersistenceByteOrder byteOrder;` | encapsulate |
| 64 | `long offset;` | encapsulate |
| 66 | `long length;` | encapsulate |
| 68 | `long targetOffset;` | encapsulate |
| 70 | `bool hasValue;` | encapsulate |
| 72 | `java::String value;` | encapsulate |
| 74 | `int labelId;` | encapsulate |
| 76 | `int parentLabelId;` | encapsulate |
| 78 | `java::String labelType;` | encapsulate |
| 79 | `java::String labelName;` | encapsulate |
| 81 | `bool hasError;` | encapsulate |
| 82 | `java::String error;` | encapsulate |

### `PersistenceLabel` (class) — `cpp/base/src/main/vsdk/toolkit/io/PersistenceLabel.h`

| Line | Attribute | Disposition |
|---|---|---|
| 19 | `static PersistenceLabel NONE;` | encapsulate |

### `Freetype2FontReader` (class) — `cpp/base/src/main/vsdk/toolkit/io/geometry/Freetype2FontReader.h`

| Line | Attribute | Disposition |
|---|---|---|
| 15 | `const java::String& characterAndItsContext) override;` | encapsulate |

### `_Reader3dsChunk` (class) — `cpp/base/src/main/vsdk/toolkit/io/geometry/max3ds/_Reader3dsChunk.h`

| Line | Attribute | Disposition |
|---|---|---|
| 49 | `PersistenceElement* data;` | SoA column (table) |
| 50 | `int id;` | SoA column (table) |
| 52 | `long end;` | SoA column (table) |

### `_Reader3dsMaterialMapping` (class) — `cpp/base/src/main/vsdk/toolkit/io/geometry/max3ds/_Reader3dsMaterialMapping.h`

| Line | Attribute | Disposition |
|---|---|---|
| 12 | `java::String materialName;` | encapsulate |
| 13 | `java::ArrayList<int> triangles;` | encapsulate |

### `_ReaderObjVertex` (class) — `cpp/base/src/main/vsdk/toolkit/io/geometry/obj/_ReaderObjVertex.h`

| Line | Attribute | Disposition |
|---|---|---|
| 9 | `int position;` | encapsulate |
| 10 | `int textureCoordinate;` | encapsulate |
| 11 | `int normal;` | encapsulate |

### `ReaderPlyResult` (class) — `cpp/base/src/main/vsdk/toolkit/io/geometry/ply/ReaderPlyResult.h`

| Line | Attribute | Disposition |
|---|---|---|
| 10 | `TriangleMesh* triangleMesh;` | encapsulate + ownership tag |
| 11 | `java::ArrayList<Vector3Dd> pointCloud;` | encapsulate |

### `_ReaderPlyProperty` (class) — `cpp/base/src/main/vsdk/toolkit/io/geometry/ply/_ReaderPlyHeader.h`

| Line | Attribute | Disposition |
|---|---|---|
| 11 | `java::String name;` | encapsulate |
| 12 | `bool list;` | encapsulate |
| 13 | `java::String countType;` | encapsulate |
| 14 | `java::String type;` | encapsulate |

### `_ReaderPlyElement` (class) — `cpp/base/src/main/vsdk/toolkit/io/geometry/ply/_ReaderPlyHeader.h`

| Line | Attribute | Disposition |
|---|---|---|
| 30 | `java::String name;` | encapsulate |
| 31 | `int count;` | encapsulate |
| 32 | `java::ArrayList<_ReaderPlyProperty> properties;` | encapsulate |

### `_ReaderPlyHeader` (class) — `cpp/base/src/main/vsdk/toolkit/io/geometry/ply/_ReaderPlyHeader.h`

| Line | Attribute | Disposition |
|---|---|---|
| 46 | `int format;` | encapsulate |
| 47 | `java::ArrayList<_ReaderPlyElement> elements;` | encapsulate |

### `_StepEntity` (class) — `cpp/base/src/main/vsdk/toolkit/io/geometry/stepCad/reader/_StepEntity.h`

| Line | Attribute | Disposition |
|---|---|---|
| 14 | `const int id;` | encapsulate |
| 15 | `const java::String name;` | encapsulate |
| 16 | `const java::ArrayList<java::String> params;` | encapsulate |

### `ProjectedVertex` (class) — `cpp/base/src/main/vsdk/toolkit/io/geometry/stl/_StlFaceTriangulator.h`

| Line | Attribute | Disposition |
|---|---|---|
| 25 | `Vector3Dd original;` | encapsulate |
| 26 | `double x;` | encapsulate |
| 27 | `double y;` | encapsulate |

### `FaceBasis` (class) — `cpp/base/src/main/vsdk/toolkit/io/geometry/stl/_StlFaceTriangulator.h`

| Line | Attribute | Disposition |
|---|---|---|
| 39 | `Vector3Dd origin;` | encapsulate |
| 40 | `Vector3Dd u;` | encapsulate |
| 41 | `Vector3Dd v;` | encapsulate |
| 42 | `Vector3Dd normal;` | encapsulate |

### `Facet` (class) — `cpp/base/src/main/vsdk/toolkit/io/geometry/stl/_StlFacetEmitter.h`

| Line | Attribute | Disposition |
|---|---|---|
| 14 | `Vector3Dd normal;` | encapsulate |
| 15 | `Vector3Dd vertex0;` | encapsulate |
| 16 | `Vector3Dd vertex1;` | encapsulate |
| 17 | `Vector3Dd vertex2;` | encapsulate |

### `ImagePersistenceTarga` (class) — `cpp/base/src/main/vsdk/toolkit/io/image/ImagePersistenceTarga.h`

| Line | Attribute | Disposition |
|---|---|---|
| 52 | `java::ArrayList<unsigned char> pixels;` | encapsulate |

### `ParsedUrl` (struct) — `cpp/base/src/main/vsdk/toolkit/io/network/WebSocketClient.h`

| Line | Attribute | Disposition |
|---|---|---|
| 11 | `java::String host;` | encapsulate |
| 12 | `int port;` | encapsulate |
| 13 | `java::String path;` | encapsulate |

### `Calligraphic2DBuffer` (class) — `cpp/base/src/main/vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h`

| Line | Attribute | Disposition |
|---|---|---|
| 40 | `double& outX1, double& outY1) const;` | encapsulate |

### `RGBAPixel` (class) — `cpp/base/src/main/vsdk/toolkit/media/image/RGBAPixel.h`

| Line | Attribute | Disposition |
|---|---|---|
| 10 | `char r;` | encapsulate |
| 11 | `char g;` | encapsulate |
| 12 | `char b;` | encapsulate |
| 13 | `char a;` | encapsulate |

### `RGBAPixelHDR` (class) — `cpp/base/src/main/vsdk/toolkit/media/image/RGBAPixelHDR.h`

| Line | Attribute | Disposition |
|---|---|---|
| 6 | `unsigned short r;` | encapsulate |
| 7 | `unsigned short g;` | encapsulate |
| 8 | `unsigned short b;` | encapsulate |
| 9 | `unsigned short a;` | encapsulate |

### `RGBPixel` (class) — `cpp/base/src/main/vsdk/toolkit/media/image/RGBPixel.h`

| Line | Attribute | Disposition |
|---|---|---|
| 11 | `char r;` | encapsulate |
| 14 | `char g;` | encapsulate |
| 17 | `char b;` | encapsulate |

### `ImageTexture` (class) — `cpp/base/src/main/vsdk/toolkit/media/solidTexture/from2d/ImageTexture.h`

| Line | Attribute | Disposition |
|---|---|---|
| 24 | `double smallTolerance) const;` | encapsulate |
| 28 | `double smallTolerance) const;` | encapsulate |
| 31 | `double bumpAmount, Vector3Dd *normal, double smallTolerance) const;` | encapsulate + ownership tag |

### `SolidTextureCoordinateMapper` (class) — `cpp/base/src/main/vsdk/toolkit/media/solidTexture/from2d/SolidTextureCoordinateMapper.h`

| Line | Attribute | Disposition |
|---|---|---|
| 20 | `double *xCoordinate, double *yCoordinate, double smallTolerance) const;` | encapsulate + ownership tag |

### `BumpTextureFixture` (class) — `cpp/base/src/main/vsdk/toolkit/media/solidTexture/procedural/BumpTextureFixture.h`

| Line | Attribute | Disposition |
|---|---|---|
| 18 | `double x, double y, double z, double bumpAmount, Vector3Dd *normal) const;` | encapsulate + ownership tag |
| 20 | `double x, double y, double z, double bumpAmount, Vector3Dd *normal) const;` | encapsulate + ownership tag |
| 23 | `double phase, int numberOfWaves, Vector3Dd *normal) const;` | encapsulate + ownership tag |
| 26 | `double phase, int numberOfWaves, Vector3Dd *normal) const;` | encapsulate + ownership tag |
| 28 | `double x, double y, double z, double bumpAmount, Vector3Dd *normal) const;` | encapsulate + ownership tag |

### `ColorTextureFixture` (class) — `cpp/base/src/main/vsdk/toolkit/media/solidTexture/procedural/ColorTextureFixture.h`

| Line | Attribute | Disposition |
|---|---|---|
| 20 | `ColorRgba *color) const;` | encapsulate + ownership tag |
| 23 | `const RGBAColorPalette *colorMap, ColorRgba *color) const;` | encapsulate + ownership tag |
| 26 | `const ColorRgba *color2, double mortar) const;` | encapsulate + ownership tag |
| 29 | `const ColorRgba *color2, double smallTolerance) const;` | encapsulate + ownership tag |
| 33 | `ColorRgba *color) const;` | encapsulate + ownership tag |
| 37 | `const RGBAColorPalette *colorMap, ColorRgba *color) const;` | encapsulate + ownership tag |
| 41 | `const RGBAColorPalette *colorMap, ColorRgba *color) const;` | encapsulate + ownership tag |
| 44 | `const RGBAColorPalette *colorMap, ColorRgba *color) const;` | encapsulate + ownership tag |
| 47 | `const RGBAColorPalette *colorMap, ColorRgba *color) const;` | encapsulate + ownership tag |

### `RuleTable` (struct) — `cpp/base/src/main/vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h`

| Line | Attribute | Disposition |
|---|---|---|
| 25 | `const char *description;` | encapsulate + ownership tag |
| 26 | `int degree;` | encapsulate |
| 27 | `int numberOfNodes;` | encapsulate |
| 28 | `double nodeU[MAXIMUM_NODES];` | encapsulate |
| 29 | `double nodeV[MAXIMUM_NODES];` | encapsulate |
| 30 | `double nodeT[MAXIMUM_NODES];` | encapsulate |
| 31 | `double weights[MAXIMUM_NODES];` | encapsulate |

### `Niederreiter31` (class) — `cpp/base/src/main/vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Niederreiter31.h`

| Line | Attribute | Disposition |
|---|---|---|
| 83 | `Point point) const;` | encapsulate |

### `Niederreiter63` (class) — `cpp/base/src/main/vsdk/toolkit/numericalAnalysis/lowDiscrepancySequences/Niederreiter63.h`

| Line | Attribute | Disposition |
|---|---|---|
| 83 | `Point point) const;` | encapsulate |

### `SolidBoundaryTessellationReport` (class) — `cpp/base/src/main/vsdk/toolkit/processing/SolidBoundaryTessellationReport.h`

| Line | Attribute | Disposition |
|---|---|---|
| 8 | `double cellSize;` | encapsulate |
| 10 | `long int nodeCounts[3];` | encapsulate |
| 13 | `long int pointClassifiedLines;` | encapsulate |
| 15 | `long int unknownNodes;` | encapsulate |
| 18 | `long int exactCrossings;` | encapsulate |
| 19 | `long int midpointCrossings;` | encapsulate |
| 22 | `long int boundaryVertices;` | encapsulate |
| 23 | `long int cellVertices;` | encapsulate |
| 26 | `long int regionCrossings;` | encapsulate |
| 27 | `long int triangles;` | encapsulate |

### `ClipSpaceLineProjector` (class) — `cpp/base/src/main/vsdk/toolkit/render/ClipSpaceLineProjector.h`

| Line | Attribute | Disposition |
|---|---|---|
| 21 | `const Vector3Dd& p1) const;` | encapsulate |
| 25 | `const Vector3Dd& p0, const Vector3Dd& p1) const;` | encapsulate |

### `ImageEntry` (struct) — `cpp/base/src/main/vsdk/toolkit/render/LabelImageCache.h`

| Line | Attribute | Disposition |
|---|---|---|
| 16 | `java::String key;` | encapsulate |
| 17 | `RGBAImageUncompressed* image;` | encapsulate + ownership tag |

### `SizeEntry` (struct) — `cpp/base/src/main/vsdk/toolkit/render/LabelImageCache.h`

| Line | Attribute | Disposition |
|---|---|---|
| 20 | `java::String key;` | encapsulate |
| 21 | `int width;` | encapsulate |
| 22 | `int height;` | encapsulate |

### `LabelImageCache` (class) — `cpp/base/src/main/vsdk/toolkit/render/LabelImageCache.h`

| Line | Attribute | Disposition |
|---|---|---|
| 50 | `int fontSize) const override;` | scratch record |

### `Interpolation` (class) — `cpp/base/src/main/vsdk/toolkit/render/Md2FrameBuilder.h`

| Line | Attribute | Disposition |
|---|---|---|
| 56 | `java::ArrayList<float> positions;` | encapsulate |
| 57 | `java::ArrayList<float> normals;` | encapsulate |
| 58 | `java::ArrayList<float> uvs;` | encapsulate |

### `RenderContext` (class) — `cpp/base/src/main/vsdk/toolkit/render/RenderContext.h`

| Line | Attribute | Disposition |
|---|---|---|
| 8 | `bool localLightingEnabled;` | scratch record |
| 9 | `bool textureEnabled;` | scratch record |
| 10 | `bool bumpMappingEnabled;` | scratch record |
| 11 | `Shader* localShader;` | scratch record |

### `TraceWorkspace` (class) — `cpp/base/src/main/vsdk/toolkit/render/TraceWorkspace.h`

| Line | Attribute | Disposition |
|---|---|---|
| 13 | `RayHit traversalCandidateHit;` | scratch record |
| 14 | `RayHit nearestHit;` | scratch record |
| 15 | `RayHit shadowCandidateHitObj;` | scratch record |
| 16 | `java::ArrayList<RayHit> reflectionHits;` | scratch record |
| 17 | `java::ArrayList<RayHit> shadingHits;` | scratch record |
| 18 | `java::ArrayList<ColorRgb> reflectionColors;` | scratch record |
| 20 | `java::ArrayList<double> mediumIndices;` | scratch record |
| 22 | `RayQueryWorkspace rayQuery;` | scratch record |
| 24 | `RenderRayStatistics rayStatistics;` | scratch record |

### `CutBox` (class) — `cpp/base/src/main/vsdk/toolkit/render/dithering/CutBox.h`

| Line | Attribute | Disposition |
|---|---|---|
| 7 | `unsigned first;` | encapsulate |
| 8 | `unsigned end;` | encapsulate |
| 9 | `uint64_t pixels;` | encapsulate |
| 10 | `unsigned low[3];` | encapsulate |
| 11 | `unsigned high[3];` | encapsulate |
| 12 | `unsigned longest;` | encapsulate |
| 13 | `unsigned score;` | encapsulate |

### `CutEntry` (class) — `cpp/base/src/main/vsdk/toolkit/render/dithering/CutEntry.h`

| Line | Attribute | Disposition |
|---|---|---|
| 7 | `uint16_t key;` | encapsulate |
| 8 | `uint32_t count;` | encapsulate |

### `Palette` (class) — `cpp/base/src/main/vsdk/toolkit/render/dithering/Dithering.h`

| Line | Attribute | Disposition |
|---|---|---|
| 11 | `unsigned count;` | encapsulate |
| 12 | `int rgb[MAX_COLORS * 3];` | encapsulate + ownership tag |

### `Gizmo2DProjector` (class) — `cpp/base/src/main/vsdk/toolkit/render/gizmo/Gizmo2DProjector.h`

| Line | Attribute | Disposition |
|---|---|---|
| 41 | `const ColorRgb& color, double opacity) override;` | encapsulate |
| 45 | `const ColorRgb& color, double opacity) override;` | encapsulate |
| 50 | `double opacity) override;` | encapsulate |
| 55 | `double opacity) override;` | encapsulate |
| 59 | `const ColorRgb& color, double opacity) override;` | encapsulate |
| 66 | `double depthBias) override;` | encapsulate |

### `Gizmo3DDrawList` (class) — `cpp/base/src/main/vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h`

| Line | Attribute | Disposition |
|---|---|---|
| 91 | `const ColorRgb& color, double opacity) override;` | encapsulate |
| 95 | `const ColorRgb& color, double opacity) override;` | encapsulate |
| 100 | `double opacity) override;` | encapsulate |
| 105 | `double opacity) override;` | encapsulate |
| 109 | `const ColorRgb& color, double opacity) override;` | encapsulate |
| 114 | `double depthBias) override;` | encapsulate |

### `OccluderIndex` (class) — `cpp/base/src/main/vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/OccluderIndex.h`

| Line | Attribute | Disposition |
|---|---|---|
| 40 | `java::ArrayList<int> *buffer) const;` | encapsulate + ownership tag |

### `GalerkinBasis` (class) — `cpp/base/src/main/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h`

| Line | Attribute | Disposition |
|---|---|---|
| 45 | `const char *description;` | encapsulate + ownership tag |
| 46 | `int size;` | encapsulate |

### `Chunk` (class) — `cpp/base/src/main/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElementTable.h`

| Line | Attribute | Disposition |
|---|---|---|
| 16 | `java::ArrayList<double> radiance;` | SoA column (table) |
| 17 | `java::ArrayList<double> receivedRadiance;` | SoA column (table) |
| 18 | `java::ArrayList<double> unShotRadiance;` | SoA column (table) |
| 19 | `java::ArrayList<double> selfEmittedRadiance;` | SoA column (table) |
| 20 | `java::ArrayList<double> diffuseReflectance;` | SoA column (table) |
| 21 | `java::ArrayList<double> area;` | SoA column (table) |
| 22 | `java::ArrayList<double> minimumArea;` | SoA column (table) |
| 23 | `java::ArrayList<double> blockerSize;` | SoA column (table) |
| 24 | `java::ArrayList<double> potential;` | SoA column (table) |
| 25 | `java::ArrayList<double> receivedPotential;` | SoA column (table) |
| 26 | `java::ArrayList<double> unShotPotential;` | SoA column (table) |
| 27 | `java::ArrayList<double> directPotential;` | SoA column (table) |
| 28 | `java::ArrayList<char> flags;` | SoA column (table) |
| 29 | `java::ArrayList<char> basisSize;` | SoA column (table) |
| 30 | `java::ArrayList<char> basisUsed;` | SoA column (table) |
| 31 | `java::ArrayList<char> childNumber;` | SoA column (table) |
| 32 | `java::ArrayList<char> hasUnShotRadiance;` | SoA column (table) |
| 33 | `java::ArrayList<int> numberOfPatches;` | SoA column (table) |
| 34 | `java::ArrayList<int> parent;` | SoA column (table) |
| 35 | `java::ArrayList<int> firstRegularChild;` | SoA column (table) |
| 38 | `ColorRgb *radianceCells;` | SoA column (table) |
| 39 | `ColorRgb *receivedRadianceCells;` | SoA column (table) |
| 40 | `ColorRgb *unShotRadianceCells;` | SoA column (table) |
| 41 | `ColorRgb *selfEmittedRadianceCells;` | SoA column (table) |
| 42 | `ColorRgb *diffuseReflectanceCells;` | SoA column (table) |
| 43 | `double *areaCells;` | SoA column (table) |
| 44 | `double *minimumAreaCells;` | SoA column (table) |
| 45 | `double *blockerSizeCells;` | SoA column (table) |
| 46 | `double *potentialCells;` | SoA column (table) |
| 47 | `double *receivedPotentialCells;` | SoA column (table) |
| 48 | `double *unShotPotentialCells;` | SoA column (table) |
| 49 | `double *directPotentialCells;` | SoA column (table) |
| 50 | `char *flagsCells;` | SoA column (table) |
| 51 | `char *basisSizeCells;` | SoA column (table) |
| 52 | `char *basisUsedCells;` | SoA column (table) |
| 53 | `char *childNumberCells;` | SoA column (table) |
| 54 | `char *hasUnShotRadianceCells;` | SoA column (table) |
| 55 | `int *numberOfPatchesCells;` | SoA column (table) |
| 56 | `int *parentCells;` | SoA column (table) |
| 57 | `int *firstRegularChildCells;` | SoA column (table) |
| 58 | `GalerkinElement **handleCells;` | SoA column (table) |

### `Chunk` (class) — `cpp/base/src/main/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinLinkListTable.h`

| Line | Attribute | Disposition |
|---|---|---|
| 14 | `java::ArrayList<char> segmentClass;` | SoA column (table) |
| 15 | `java::ArrayList<int> segment;` | SoA column (table) |
| 16 | `java::ArrayList<int> size;` | SoA column (table) |
| 18 | `char *segmentClassCells;` | SoA column (table) |
| 19 | `int *segmentCells;` | SoA column (table) |
| 20 | `int *sizeCells;` | SoA column (table) |

### `SegmentChunk` (class) — `cpp/base/src/main/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinLinkListTable.h`

| Line | Attribute | Disposition |
|---|---|---|
| 25 | `java::ArrayList<int> rows;` | SoA column (table) |
| 26 | `int *rowCells;` | SoA column (table) |

### `Chunk` (class) — `cpp/base/src/main/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinLinkTable.h`

| Line | Attribute | Disposition |
|---|---|---|
| 16 | `java::ArrayList<int> receiver;` | SoA column (table) |
| 17 | `java::ArrayList<int> source;` | SoA column (table) |
| 18 | `java::ArrayList<double> coefficients;` | SoA column (table) |
| 19 | `java::ArrayList<double> deltaK;` | SoA column (table) |
| 20 | `java::ArrayList<char> visibility;` | SoA column (table) |
| 21 | `java::ArrayList<char> receiverBasisSize;` | SoA column (table) |
| 22 | `java::ArrayList<char> sourceBasisSize;` | SoA column (table) |
| 23 | `java::ArrayList<char> receiverCubatureSize;` | SoA column (table) |
| 25 | `int *receiverCells;` | SoA column (table) |
| 26 | `int *sourceCells;` | SoA column (table) |
| 27 | `double *coefficientCells;` | SoA column (table) |
| 28 | `double *deltaKCells;` | SoA column (table) |
| 29 | `char *visibilityCells;` | SoA column (table) |
| 30 | `char *receiverBasisSizeCells;` | SoA column (table) |
| 31 | `char *sourceBasisSizeCells;` | SoA column (table) |
| 32 | `char *receiverCubatureSizeCells;` | SoA column (table) |
| 33 | `Interaction *links;` | SoA column (table) |

### `GalerkinState` (class) — `cpp/base/src/main/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h`

| Line | Attribute | Disposition |
|---|---|---|
| 104 | `int iterationNumber;` | encapsulate |
| 105 | `bool hierarchical;` | encapsulate |
| 106 | `int importanceDriven;` | encapsulate |
| 107 | `int clustered;` | encapsulate |
| 108 | `GalerkinIterationMethod galerkinIterationMethod;` | encapsulate |
| 109 | `int numberOfThreads;` | encapsulate |
| 110 | `int lazyLinking;` | encapsulate |
| 111 | `int exactVisibility;` | encapsulate |
| 112 | `int multiResolutionVisibility;` | encapsulate |
| 113 | `int useConstantRadiance;` | encapsulate |
| 114 | `int useAmbientRadiance;` | encapsulate |
| 115 | `ColorRgb constantRadiance;` | encapsulate |
| 116 | `ColorRgb ambientRadiance;` | encapsulate |
| 117 | `GalerkinShaftCullMode shaftCullMode;` | encapsulate |
| 120 | `GalerkinElement *topCluster;` | encapsulate + ownership tag |
| 123 | `GalerkinErrorNorm errorNorm;` | encapsulate |
| 124 | `double relMinElemArea;` | encapsulate |
| 126 | `double relLinkErrorThreshold;` | encapsulate |
| 129 | `double refinementMinimumArea;` | encapsulate |
| 130 | `double refinementRadianceErrorThreshold;` | encapsulate |
| 131 | `double refinementPowerErrorThresholdNumerator;` | encapsulate |
| 132 | `double refinementMaxDirectPotential;` | encapsulate |
| 134 | `GalerkinBasisType basisType;` | encapsulate |
| 137 | `GalerkinClusteringStrategy clusteringStrategy;` | encapsulate |
| 141 | `ScratchVisibilityWorkspace *scratchVisibilityWorkspace;` | encapsulate + ownership tag |
| 142 | `int scratchFrameBufferSize;` | encapsulate |
| 144 | `long long lastClock;` | encapsulate |
| 145 | `double cpuSeconds;` | encapsulate |
| 147 | `ShaftCullStrategy shaftCullStrategy;` | encapsulate |
| 150 | `FormFactorWorkspace *formFactorWorkspace;` | encapsulate + ownership tag |

### `GalerkinVisibilityQuery` (class) — `cpp/base/src/main/vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityQuery.h`

| Line | Attribute | Disposition |
|---|---|---|
| 31 | `GalerkinVisibilityWorkspace *workspace) const = 0;` | encapsulate + ownership tag |

### `ShaftPlane` (class) — `cpp/base/src/main/vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/ShaftPlane.h`

| Line | Attribute | Disposition |
|---|---|---|
| 7 | `double normal[3];` | encapsulate |
| 8 | `double constantCoefficient;` | encapsulate |

### `GlslSourcePreprocessor` (class) — `cpp/base/src/main/vsdk/toolkit/render/glsl/GlslSourcePreprocessor.h`

| Line | Attribute | Disposition |
|---|---|---|
| 21 | `java::String* outProblem, java::ArrayList<java::String>* outSourceNames) const;` | encapsulate + ownership tag |

### `HiddenLineQuerySolid` (class) — `cpp/base/src/main/vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h`

| Line | Attribute | Disposition |
|---|---|---|
| 20 | `SimpleBody* body;` | encapsulate + ownership tag |
| 21 | `PolyhedralBoundedSolid* solid;` | encapsulate + ownership tag |
| 22 | `bool ownsSolid;` | encapsulate |

### `HiddenLineRenderer` (class) — `cpp/base/src/main/vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h`

| Line | Attribute | Disposition |
|---|---|---|
| 39 | `static int debugEdgeIndex;` | encapsulate |

### `AppelSegmentDump` (class) — `cpp/base/src/main/vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h`

| Line | Attribute | Disposition |
|---|---|---|
| 43 | `double tStart;` | encapsulate |
| 44 | `double tEnd;` | encapsulate |
| 45 | `Vector3Dd start;` | encapsulate |
| 46 | `Vector3Dd end;` | encapsulate |
| 47 | `Vector3Dd midpoint;` | encapsulate |
| 48 | `int midpointQuantitativeInvisibility;` | encapsulate |
| 49 | `java::ArrayList<int> midpointContributorFaceIds;` | encapsulate |
| 50 | `java::String classification;` | encapsulate |

### `AppelEventDump` (class) — `cpp/base/src/main/vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h`

| Line | Attribute | Disposition |
|---|---|---|
| 60 | `double lineParameter;` | encapsulate |
| 61 | `int deltaQI;` | encapsulate |
| 62 | `int contourEdgeIndex;` | encapsulate |
| 63 | `int visibleFaceId;` | encapsulate |

### `AppelEdgeDump` (class) — `cpp/base/src/main/vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h`

| Line | Attribute | Disposition |
|---|---|---|
| 75 | `int edgeIndex;` | encapsulate |
| 76 | `int edgeType;` | encapsulate |
| 77 | `java::String edgeTypeName;` | encapsulate |
| 78 | `int face1Id;` | encapsulate |
| 79 | `int face2Id;` | encapsulate |
| 80 | `Vector3Dd start;` | encapsulate |
| 81 | `Vector3Dd end;` | encapsulate |
| 82 | `int initialQuantitativeInvisibility;` | encapsulate |
| 83 | `java::ArrayList<AppelSegmentDump> segments;` | encapsulate |
| 84 | `java::ArrayList<AppelEventDump> events;` | encapsulate |

### `AppelAlgorithmDump` (class) — `cpp/base/src/main/vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h`

| Line | Attribute | Disposition |
|---|---|---|
| 95 | `java::ArrayList<AppelEdgeDump> edges;` | encapsulate |

### `_AppelEdgeCache` (class) — `cpp/base/src/main/vsdk/toolkit/render/hiddenLine/_AppelRenderGeneration.h`

| Line | Attribute | Disposition |
|---|---|---|
| 24 | `int edgeType;` | scratch record |
| 25 | `bool onSequence;` | scratch record |
| 26 | `Vector3Dd start;` | scratch record |
| 27 | `Vector3Dd end;` | scratch record |
| 28 | `Vector3Dd direction;` | scratch record |
| 29 | `SimpleBody* ownerBody;` | scratch record |
| 30 | `PolyhedralBoundedSolid* ownerSolid;` | scratch record |
| 31 | `_PolyhedralBoundedSolidFace* visibleEdgeForContourLine;` | scratch record |
| 32 | `SimpleBody* visibleEdgeBody;` | scratch record |
| 33 | `_PolyhedralBoundedSolidFace* leftFace;` | scratch record |
| 34 | `_PolyhedralBoundedSolidFace* rightFace;` | scratch record |
| 35 | `int edgeIndex;` | scratch record |
| 40 | `int ordinal;` | scratch record |

### `_AppelRenderGeneration` (class) — `cpp/base/src/main/vsdk/toolkit/render/hiddenLine/_AppelRenderGeneration.h`

| Line | Attribute | Disposition |
|---|---|---|
| 71 | `java::ArrayList<HiddenLineQuerySolid> solids;` | encapsulate |
| 73 | `java::ArrayList<_AppelEdgeCache*> cache;` | encapsulate + ownership tag |
| 74 | `java::ArrayList<_AppelEdgeCache*> contourCache;` | encapsulate + ownership tag |
| 75 | `const Camera* camera;` | encapsulate + ownership tag |
| 77 | `ClipSpaceLineProjector* projector;` | encapsulate + ownership tag |
| 78 | `bool collectDiagnostics;` | encapsulate |
| 80 | `int debugEdgeIndex;` | encapsulate |
| 84 | `bool onlyPolyhedralBoundedSolids;` | encapsulate |

### `_AppelEdgeOutput` (class) — `cpp/base/src/main/vsdk/toolkit/render/hiddenLine/_AppelRenderGeneration.h`

| Line | Attribute | Disposition |
|---|---|---|
| 93 | `Calligraphic2DBuffer* visibleContourLines;` | encapsulate + ownership tag |
| 94 | `Calligraphic2DBuffer* visibleNonContourLines;` | encapsulate + ownership tag |
| 95 | `Calligraphic2DBuffer* hiddenLines;` | encapsulate + ownership tag |
| 98 | `java::ArrayList<HiddenLineRenderer::AppelEdgeDump>* edgeDumps;` | encapsulate + ownership tag |
| 101 | `java::ArrayList<java::String>* debugMessages;` | encapsulate + ownership tag |

### `_WeilerAthertonArea` (class) — `cpp/base/src/main/vsdk/toolkit/render/hiddenSurface/HiddenSurfaceRenderer.h`

| Line | Attribute | Disposition |
|---|---|---|
| 30 | `Polygon2D* const polygon;` | encapsulate + ownership tag |
| 31 | `double minX;` | encapsulate |
| 32 | `double minY;` | encapsulate |
| 33 | `double maxX;` | encapsulate |
| 34 | `double maxY;` | encapsulate |
| 36 | `double area;` | encapsulate |
| 38 | `double perimeter;` | encapsulate |

### `_WeilerAthertonSourcePolygon` (class) — `cpp/base/src/main/vsdk/toolkit/render/hiddenSurface/HiddenSurfaceRenderer.h`

| Line | Attribute | Disposition |
|---|---|---|
| 54 | `_WeilerAthertonArea* templateArea;` | encapsulate + ownership tag |
| 58 | `double depthSlopeX;` | encapsulate |
| 59 | `double depthSlopeY;` | encapsulate |
| 60 | `double depthOffset;` | encapsulate |
| 62 | `double nearestDepth;` | encapsulate |
| 63 | `SimpleBody* body;` | encapsulate + ownership tag |
| 64 | `_PolyhedralBoundedSolidFace* face;` | encapsulate + ownership tag |
| 66 | `InfinitePlane* worldPlane;` | encapsulate + ownership tag |
| 69 | `bool complete;` | encapsulate |
| 72 | `_WeilerAthertonSourcePolygon* original;` | encapsulate + ownership tag |

### `_WeilerAthertonPiece` (class) — `cpp/base/src/main/vsdk/toolkit/render/hiddenSurface/HiddenSurfaceRenderer.h`

| Line | Attribute | Disposition |
|---|---|---|
| 82 | `_WeilerAthertonArea* const area;` | encapsulate + ownership tag |
| 83 | `_WeilerAthertonSourcePolygon* const source;` | encapsulate + ownership tag |

### `_WeilerAthertonLitFace` (class) — `cpp/base/src/main/vsdk/toolkit/render/hiddenSurface/HiddenSurfaceRenderer.h`

| Line | Attribute | Disposition |
|---|---|---|
| 93 | `bool whole;` | encapsulate |
| 96 | `java::ArrayList<java::ArrayList<java::ArrayList<Vector3Dd> > > regions;` | encapsulate |

### `_WeilerAthertonShadedPart` (class) — `cpp/base/src/main/vsdk/toolkit/render/hiddenSurface/HiddenSurfaceRenderer.h`

| Line | Attribute | Disposition |
|---|---|---|
| 128 | `_WeilerAthertonArea* area;` | encapsulate + ownership tag |
| 129 | `java::ArrayList<Light*> lights;` | encapsulate + ownership tag |

### `VisiblePolygon` (class) — `cpp/base/src/main/vsdk/toolkit/render/hiddenSurface/HiddenSurfaceRenderer.h`

| Line | Attribute | Disposition |
|---|---|---|
| 147 | `Polygon2D* const area;` | encapsulate + ownership tag |
| 149 | `SimpleBody* const body;` | encapsulate + ownership tag |
| 151 | `_PolyhedralBoundedSolidFace* const face;` | encapsulate + ownership tag |
| 153 | `const InfinitePlane worldPlane;` | encapsulate |
| 156 | `java::ArrayList<Light*>* const lights;` | encapsulate + ownership tag |

### `FillEdge` (struct) — `cpp/base/src/main/vsdk/toolkit/render/raster/Rasterizer2D.h`

| Line | Attribute | Disposition |
|---|---|---|
| 26 | `int yMin;` | encapsulate |
| 27 | `int yMaxExclusive;` | encapsulate |
| 28 | `double xAtCurrentY;` | encapsulate |
| 29 | `double inverseSlope;` | encapsulate |
| 30 | `int sortOrder;` | encapsulate |

### `DepthBufferEncoder` (class) — `cpp/base/src/main/vsdk/toolkit/render/raytracing/DepthBufferEncoder.h`

| Line | Attribute | Disposition |
|---|---|---|
| 37 | `double distance) const;` | encapsulate |

### `RenderPass` (struct) — `cpp/base/src/main/vsdk/toolkit/render/raytracing/SimpleRaytracer.h`

| Line | Attribute | Disposition |
|---|---|---|
| 38 | `const PreparedSimpleScene* scene;` | encapsulate + ownership tag |
| 39 | `java::ArrayList<Light*>* lights;` | encapsulate + ownership tag |
| 40 | `Background* background;` | encapsulate + ownership tag |
| 41 | `RenderContext context;` | encapsulate |
| 42 | `java::ArrayList<int> detailMasks;` | encapsulate |

### `PathVertex` (class) — `cpp/base/src/main/vsdk/toolkit/render/sampling/PathVertex.h`

| Line | Attribute | Disposition |
|---|---|---|
| 11 | `Vector3Dd inDirT;` | encapsulate |
| 12 | `Vector3Dd inDirF;` | encapsulate |
| 13 | `Vector3Dd normal;` | encapsulate |
| 15 | `double geometricFactor;` | encapsulate |
| 16 | `double pdfFromPrev;` | encapsulate |
| 17 | `double pdfFromNext;` | encapsulate |
| 18 | `double rrPdfFromNext;` | encapsulate |
| 20 | `double accumulatedRussianRouletteFactors;` | encapsulate |
| 22 | `ColorRgb bsdfEval;` | encapsulate |
| 24 | `int usedComponents;` | encapsulate |
| 25 | `int accUsedComponents;` | encapsulate |
| 27 | `PathRayType rayType;` | encapsulate |
| 28 | `int depth;` | encapsulate |

### `LightingShader` (class) — `cpp/base/src/main/vsdk/toolkit/render/shaders/LightingShader.h`

| Line | Attribute | Disposition |
|---|---|---|
| 31 | `TraceWorkspace* workspace) override;` | encapsulate + ownership tag |

### `LocalShadingResult` (struct) — `cpp/base/src/main/vsdk/toolkit/render/shaders/Shader.h`

| Line | Attribute | Disposition |
|---|---|---|
| 16 | `Vector3Dd normal;` | encapsulate |
| 17 | `ColorRgb color;` | encapsulate |
