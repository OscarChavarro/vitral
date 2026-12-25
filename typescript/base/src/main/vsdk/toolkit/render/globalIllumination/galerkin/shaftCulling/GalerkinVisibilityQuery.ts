import type { WorkerTransferValue } from "../../../../../../java/concurrent/WorkerProtocol.js";
import type { Ray } from "../../../../environment/geometry/element/Ray.js";
import type { GalerkinRayExclusions } from "./GalerkinRayExclusions.js";
import type { GalerkinVisibilityWorkspace } from "./GalerkinVisibilityWorkspace.js";

/**
The visibility query a Galerkin solve needs from its host: whether a ray is
blocked by some face of the GalerkinFaceTable. Faces are known by their index
in that table, and the exclusions are sets of face indices
(GalerkinRayExclusions), so the solver does not know how the host stores or
indexes its scene. The host implements it with whatever spatial index it has;
the solver tests its own candidate lists (shaft culling) without it.

Shared, read-only: every query writes only to the distance and the workspace
it is given, so one query serves every thread, each one with its own
workspace.

TypeScript: the threads of parallel Jacobi (RefinementWorkers) are workers
with heaps of their own, so a query that serves them describes itself
(describeForWorkers) and every worker makes its own query from that
description (RefinementWorkerRuntime.run takes the host's restorer).
*/
export abstract class GalerkinVisibilityQuery {
    protected constructor() {}

    /** A new workspace for one thread; the caller owns it */
    /// OWN (return): new workspace; the caller owns it
    public abstract newWorkspace(): GalerkinVisibilityWorkspace;

    /**
    Some face, front facing the ray and not excluded, that the ray hits at a
    distance in [minimumDistance, maximumDistance[0]]: returns its face index
    and sets maximumDistance[0] to its distance, or returns -1 and leaves
    maximumDistance[0] unchanged when there is none. Which blocker is returned
    when several are hit is up to the host; the visibility answer is the same
    */
    /// BORROW: `rayRef`, `maximumDistanceRef`, `workspaceRef`: valid during the call
    public abstract anyFrontFaceHit(
        rayRef: Ray,
        minimumDistance: number,
        maximumDistanceRef: number[],
        exclusions: GalerkinRayExclusions,
        workspaceRef: GalerkinVisibilityWorkspace,
    ): number;

    /**
    TypeScript, parallel Jacobi: what a worker needs to make a query that
    answers as this one (its host's scene, as shareable data), or null when
    this query cannot serve other workers (the refinement then runs in one
    thread)
    */
    public describeForWorkers(_epsilon: number): WorkerTransferValue | null {
        return null;
    }
}
