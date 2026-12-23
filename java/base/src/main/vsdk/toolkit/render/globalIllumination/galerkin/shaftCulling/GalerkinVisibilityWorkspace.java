package vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling;

/**
Per-thread scratch of a GalerkinVisibilityQuery. Its content is known only
to the query that created it (GalerkinVisibilityQuery.newWorkspace()); the
solver only owns it and passes it back on every query.

Workspace: mutable, owned by one thread at a time.
*/
public abstract class GalerkinVisibilityWorkspace {
    protected GalerkinVisibilityWorkspace() {
    }
}
