package vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling;

import vsdk.toolkit.environment.geometry.element.Ray;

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
*/
public abstract class GalerkinVisibilityQuery {
    protected GalerkinVisibilityQuery() {
    }

    /** A new workspace for one thread; the caller owns it */
    /// OWN (return): new workspace; the caller holds it.
    public abstract GalerkinVisibilityWorkspace newWorkspace();

    /**
    Some face, front facing the ray and not excluded, that the ray hits at a
    distance in [minimumDistance, maximumDistance[0]]: returns its face index
    and sets maximumDistance[0] to its distance, or returns -1 and leaves
    maximumDistance[0] unchanged when there is none. Which blocker is returned
    when several are hit is up to the host; the visibility answer is the same
    */
    /// BORROW: `rayRef`, `maximumDistanceRef`, `workspaceRef`: valid during the call.
    public abstract int anyFrontFaceHit(
        Ray rayRef,
        double minimumDistance,
        double[] maximumDistanceRef,
        GalerkinRayExclusions exclusions,
        GalerkinVisibilityWorkspace workspaceRef);
}
