# Ownership defects: environment/geometry

Paths are relative to `cpp/base/src/main/vsdk/toolkit/environment/geometry` unless they start with `cpp/`.
`PBS` = `volume/polyhedralBoundedSolid`, `OPS` = `geometricProcessing/polyhedralBoundedSolidOperators`.
All of them were found by reading the code; none was reproduced with a run.

## Leaks in normal execution

- **[FIXED 2026-12-25, C++ and Turbo C++]** `PBS/PolyhedralBoundedSolidTopologyEditing.cpp:160` (`removeLoop`), `:313` (`removeEdgeRecord`), `:330` (`removeEmptyLoopAndFaceIfNeeded`) and `:395-396` (`zipConsecutiveGeometricDanglingEdgePair`): loops, faces, edges and half-edges are taken out of their lists but not retired, so nobody deletes them. The destructor of the solid only sees the lists and the `retired*` lists. The Euler operators do retire (`PolyhedralBoundedSolidEulerOperators.cpp:434-439`).
  Fix: call `solid->retireLoop/retireFace/retireEdge/retireHalfEdge` after taking each node out (`removeLoop` needs the solid as a parameter). `retireLoop` clears `halfEdgesList` without deleting: retire the half-edges of a degenerate loop first.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `OPS/booleans/topology/_PolyhedralBoundedSolidSetFinisher.cpp:130,138`: same case; the pruned face (with its loop and half-edge) and its edge are removed from the lists and lost.
  Fix: retire half-edge, loop, face and edge.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `PBS/PolyhedralBoundedSolidRepair.cpp:85`: vertices without half-edge are removed from `verticesList` and lost.
  Fix: `solid->retireVertex(v)` before the `remove`.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `cpp/base/src/main/vsdk/toolkit/render/hiddenLine/WireframeRenderer.cpp:151` (`processBrep`): the solid returned by `Volume::exportToPolyhedralBoundedSolid` is never deleted; a new one is lost for each volume and frame. `HiddenLineRenderer.cpp:967` does it well.
  Fix: at the end of the method, `if ( brep != volume ) delete brep;`.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `surface/ParametricBiCubicPatch.h:28` (`contourCurve`): the patch never deletes the curve and nobody else does. `io/geometry/ParametricBiCubicPatchPersistence.cpp:58` returns a patch with a new curve; `cpp/testsuite/ApplicationCases/SceneEditorApplication/src/application/commands/GeometryCreationCommandsExecutor.cpp:427` says in a comment that it is not deleted.
  Fix: the patch owns the curve (delete in the destructor, in `setContourCurve` and in `buildFergusonPatch`), with copy forbidden or deep, and drop the deletes that the tests do through `getContourCurve`.

## Conditional ownership

- **[FIXED 2026-12-25, C++ and Turbo C++]** `PBS/PolyhedralBoundedSolid.cpp:789` returns `this`, while every other volume returns a new solid. Each caller needs its own guard (`HiddenLineRenderer.cpp:967`, `_WrlGeometryNodeExporter.cpp:356`, `VulkanPreparedScene.cpp:66`, `OpenGL4VolumeRenderer.cpp:41`, `BrepExportCache.cpp:38`); one that forgets it deletes the solid of the scene.
  Fix: return `PolyhedralBoundedSolidStructuralCopy::copy(this)` and keep the `dynamic_cast` of the callers that want to avoid the copy, removing the comparison guards.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `PBS/PolyhedralBoundedSolid.cpp:623` (`cachedFacePlane`): returns a pointer of `queryPlaneCache` during visibility queries and a new plane otherwise. Four callers repeat `if ( !borrowedPlanes ) delete plane` (`PolyhedralBoundedSolidPredicates.cpp:72,134,209,299`).
  Fix: `bool facePlane(int faceIndex, InfinitePlane& out)`, which copies the value; nobody deletes anything.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `surface/TriangleMesh.h:40` (`materials` with `ownsMaterials`): the list is owned or borrowed depending on a flag.
  Fix: always borrow in the mesh and keep the owned ones in `TriangleMeshGroup` or in the scene, or always own with copies.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `surface/Md2Mesh.h:49` (`skins`): the class says nothing about who deletes the images; only the program does it (`cpp/testsuite/OpenGL4Examples/MD2Example/src/model/DebuggerModel.cpp:63`).
  Fix: `ownsSkins` is not enough; let the mesh own the skins and delete them in its destructor, and remove the loop of the program.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `surface/TriangleMeshGroup.cpp:415`: `exportToTriangleMeshGroup` returns `this`, while `TriangleMesh` and `QuadMesh` return a new group. Only a test calls this one today.
  Fix: return `new TriangleMeshGroup(*this)`, or remove the method.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `geometricProcessing/SurfaceRayIntersection.cpp:19` (minor): `mm` is a local array or a new one, depending on `usePrepared`.
  Fix: when it is not prepared, copy the six values to `prepared`, delete the new array at once and use `prepared` always.

## Shallow copies that can delete twice

- **[FIXED 2026-12-25, C++ and Turbo C++]** `surface/TriangleMesh.h:72`: `operator=` is `default`, so it copies `materials` and `ownsMaterials`: both meshes delete the same materials, and those that the target owned are lost. The copy constructor does clear the flag. No case found today where the source has the flag set.
  Fix: write the assignment as the copy constructor does, deleting the owned materials of the target first.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `surface/TriangleMeshGroup.h`: it declares the copy constructor and not the assignment; the implicit one copies `ownedMaterials` and `ownedTextures`.
  Fix: declare it `= delete`, or copy only what the copy constructor copies.
- **[FIXED 2026-12-25, C++ and Turbo C++]** Classes with raw owned pointers, a destructor that deletes and no copy control: `Polygon2D`, `_Polygon2DWA`, `_CircularDoubleLinkedList`, `WeilerAthertonPolygonClipper`, `Arrow`, `FunctionalExplicitSurface`, `VoxelVolume`, `PolyhedralBoundedSolid`, `_PolyhedralBoundedSolidFace`, `_PolyhedralBoundedSolidLoop`, `PatchNode`, `_MeshBuilder`, `TriangulationPieceIndex`, `_PolyhedralBoundedSolidSetNeighborhoodClassifier`. An accidental copy deletes twice. No failing copy found.
  Fix: copy constructor and assignment `= delete`. `Polygon2D` is returned by value (`CairoPdfMarkerRenderer.cpp:74`), so it needs a real copy or move, or an output parameter.

## Leaks when an exception is thrown

- **[FIXED 2026-12-25, C++ and Turbo C++]** `OPS/booleans/_PolyhedralBoundedSolidSetOperator.cpp:575-604` (`setOp`): it only catches `PolyhedralBoundedSolidOperationException`; with any other one (for example the `VSDKFatalException` of `lkef`) `untouchedA`, `untouchedB`, `copyA` and `copyB` are lost.
  Fix: `catch ( ... )` that deletes the four and throws again, as `PolyhedralBoundedSolidModeler::setOp` does.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `OPS/slicing/_PolyhedralBoundedSolidSplitter.cpp:742-775,1183-1235`: `work`, `first`, `second` and the shells are lost if a phase throws.
  Fix: same `catch ( ... )`, releasing through `releaseIntermediate`.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `OPS/PolyhedralBoundedSolidModeler.cpp:37` (`BoundaryRepresentationFromCurveBuildState::solid`): lost if `createBrepFromParametricCurve` throws.
  Fix: a destructor of the state that deletes it, and set it to null when it is returned.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `OPS/fixtures/CsgKurlanderBowlFixture.cpp:56-75` and `OPS/fixtures/SimpleTestGeometryLibrary.cpp:51-60`: `booleanOp*` and `unionAndRelease` own `a` and `b` but lose them when `setOp` throws.
  Fix: `catch ( ... ) { delete a; delete b; throw; }`.

## Global state

- **[OPEN, documented 2026-12-25: one thread at a time; the redesign with a context object is pending]** `geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.h:34-38`: `queryNodes`, `trapezoids`, `segments` and their indexes are static and without a lock. Two triangulations at the same time, in two threads, damage each other.
  Fix: a context object created by `MonotoneDecompositionTriangulator` that owns the tables and is passed by reference.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `OPS/booleans/_PolyhedralBoundedSolidSetOperator.h` (`ownedNamespace`) and `OPS/_PolyhedralBoundedSolidOperator.h:44` (`idNamespace`): the last namespace is never deleted, and it is only safe because `PolyhedralBoundedSolidModeler::KERNEL_LOCK` protects every call.
  Fix: make it part of `_SetOperationContext`, created and deleted by `runPipeline`.
- **[FIXED 2026-12-25, C++; not applicable in Turbo C++: the lock is a function static]** `OPS/PolyhedralBoundedSolidModeler.h:149` (`KERNEL_LOCK`): created at program start and never deleted. Harmless.
  Fix: a static object instead of a pointer.
