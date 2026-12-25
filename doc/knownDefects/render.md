# Ownership defects, batch render

Paths are relative to `vsdk/toolkit/render`; `galerkin/` is `globalIllumination/galerkin/`. Found by reading; nothing was compiled or run.

## Real today

- **[FIXED 2026-12-25, C++ and Turbo C++]** `hiddenLine/WireframeRenderer.cpp:151` `processBrep` never deletes the result of `exportToPolyhedralBoundedSolid()`. Leaks one whole B-rep per `Solid` body and per call for every solid except `PolyhedralBoundedSolid` (the only implementation that returns `this`; the others build a new solid). `HiddenLineRenderer.cpp:967` already makes this distinction.
  Fix: at the end of `processBrep`, `if ( static_cast<Geometry*>(brep) != body->getGeometry() ) delete brep;`.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `galerkin/linking/LinkingSimpleStrategy.cpp:54-61` use after scope. `boundingBox` is a local of the `else` block, `Shaft::constructFromBoundingBoxes` keeps its address (`Shaft.cpp:144`), and `doCulling` reads it (`Shaft.cpp:529`, `654`) after the block ended. Happens with `ALWAYS_DO_SHAFT_CULLING` and no exact visibility. `HierarchicalRefinementStrategy.cpp:58` avoids the same error, with a comment.
  Fix: declare `AxisAlignedBoundingBox boundingBox = faces->getBounds(face);` before the `if ( galerkinState->getExactVisibility() )`.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `raytracing/SimpleRaytracer.cpp:246-277` `ownScene` and the shader of the `RenderContext` leak when `assertSceneUnmodifiedDuringRender` throws; the deletes are the last two lines. `RenderContext` is also a value that is copied and carries an owned shader.
  Fix: a small class local to the file, with both pointers and a destructor that deletes them; `RenderContext` stays as a borrower.

## Latent (wrong for some order of calls)

- **[FIXED 2026-12-25, C++ and Turbo C++]** `galerkin/clustering/ScratchVisibilityStrategy.cpp:93` `scratchInit` replaces the workspace of the state without a delete, so a second `GalerkinSolver::initialize` with Z_VISIBILITY and no `terminate` leaks it. `GalerkinSolver::terminate` and `~GalerkinSolver` (`GalerkinSolver.cpp:25`, `305`) release it only when the strategy is still Z_VISIBILITY: a change of strategy in between leaks it. rpkCpp calls `terminate` before each `initialize`, but its options can change the strategy.
  Fix: call `scratchTerminate` (safe with null) first in `scratchInit`, and without condition in `terminate` and in the destructor.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `galerkin/clustering/ClusterCreationStrategy.cpp` `destroyClusterHierarchy` leaves the `parent` of the surface elements pointing to deleted clusters. In the other direction, `GalerkinSolver::destroyTopLevelElement` or `createTopLevelElement` while the clusters live leaves deleted elements in the lists of the clusters, and `destroyClusterHierarchy` calls `isCluster()` on them. rpkCpp terminates first, so it is not hit there.
  Fix: `setParent(nullptr)` on the children that are not clusters; call `destroyClusters()` first in `destroyTopLevelElement` when the element has a parent.
- **[OPEN, documented 2026-12-25: validity and threads stated in the comment]** `SpherePolyhedralCache.cpp:171` process-wide table without an owner. `obtain` returns an entry after the lock is released, and an `obtain` on a full table (256) or `clear` deletes all the entries, also those in use. Only the unit test calls `clear`; the callers are the OpenGL1 and OpenGL4 sphere renderers.
  Fix: make the cache an object owned by each renderer. Smaller option: document that the result is valid only until the next `obtain`.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `galerkin/GalerkinSolver.cpp:119` `setVisibility` with the workspace that the solver already owns deletes it and then keeps the pointer. No caller does it today.
  Fix: skip `deleteVisibilityWorkspace` when `serialWorkspace == visibilityWorkspace`.

## Conditional or split ownership (blocks the Rust port)

- **[FIXED 2026-12-25, C++ and Turbo C++]** `hiddenLine/HiddenLineRenderer.h:21` `solid` is owned only when `ownsSolid` is true.
  Fix: a list `ownedSolids` in `_AppelRenderGeneration`, filled at `HiddenLineRenderer.cpp:967` and deleted in its destructor; the field becomes BORROW and the flag goes away.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `galerkin/hierarchicalModel/GalerkinElement.h:75` the list `irregularSubElements` is not deleted by `~GalerkinElement`, only by `ClusterCreationStrategy::destroyClusterHierarchy`.
  Fix: `delete irregularSubElements` (the list only) in the destructor, and remove it from the strategy.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `galerkin/hierarchicalModel/GalerkinState.h:51,120,141` the top-level elements, `topCluster` and the scratch workspace are kept by the state but deleted by `GalerkinSolver`; a state used alone leaks them. In rpkCpp the state is always inside a solver.
  Fix: move the three deletes to `~GalerkinState`, before `delete elements`, and let the solver call methods of the state.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `galerkin/linking/LinkingClusteredStrategy.cpp:49-122` `K` and `deltaK` are cells of a pool or heap memory, by flags. The pool is a mutable static without a lock, shared by all solvers.
  Fix: `double K[MAX_BASIS_SIZE * MAX_BASIS_SIZE]` and `double deltaK` as local variables; remove the pool.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `hiddenSurface/HiddenSurfaceRenderer.cpp:1195` and `:1357` a local polygon is owned or borrowed by the value of `attempt` or `ownsRemaining`.
  Fix: two pointers, one for the owned polygon (null at first) and one that is only read.
- **[FIXED 2026-12-25, C++; not applicable in Turbo C++: no static `entries`]** `hiddenLine/HiddenLineRenderer.cpp:75` the static list `entries` is never deleted (one small list for each process).
  Fix: in `release`, under the mutex, delete it and set it to 0 when it is empty.
- **[FIXED 2026-12-25, C++ and Turbo C++]** `gizmo/CameraControlGizmo2DPainter.h:52` compares the address of the last gizmo only: a new gizmo at the address of a deleted one shows the old parts.
  Fix: a `reset()` that the owner of the gizmo calls when it replaces it.
