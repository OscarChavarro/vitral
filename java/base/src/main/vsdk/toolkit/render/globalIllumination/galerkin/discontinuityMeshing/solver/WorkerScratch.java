package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.genericPolygonClipper.WeilerAthertonPolygonClipper;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityQuery;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityWorkspace;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;

/**
The mutable buffers of one worker of the discontinuity meshing solver: its
workspace for the visibility queries of the solve, a
Weiler-Atherton clipper (it has mutable state), the elements
whose split it requests during a refinement round, and its counters.
Owned and used by one thread at a time.

Java adaptation: it also holds the cells that stand for C++ stack values of
the form factor code (the distance of a shadow ray, the visible kernel, the
source cubature nodes), so that the hot loops do not allocate them.
*/
public final class WorkerScratch {
    private static final int MAXIMUM_SOURCE_NODES = 20;

    /// OWN: part of this object; released with it.
    private final GalerkinVisibilityWorkspace visibilityWorkspace;
    private final WeilerAthertonPolygonClipper clipper;
    /// ARENA: elements of the patch meshes; valid during one refinement round; released with their
    /// patch mesh.
    private final ArrayList<TriangleElement> splitRequests;
    private long shadowRays;
    private long linksToRefine;
    private final double[] shadowRayDistance;
    private final double[] visibleKernel;
    private final Vector3Dd[] sourceNodes;

    /// BORROW: `visibilityQueryRef`: valid during the call.
    public WorkerScratch(GalerkinVisibilityQuery visibilityQueryRef) {
        visibilityWorkspace = visibilityQueryRef.newWorkspace();
        clipper = new WeilerAthertonPolygonClipper();
        splitRequests = new ArrayList<>();
        shadowRays = 0;
        linksToRefine = 0;
        shadowRayDistance = new double[1];
        visibleKernel = new double[1];
        sourceNodes = new Vector3Dd[MAXIMUM_SOURCE_NODES];
    }

    /// BORROW (return): attribute `visibilityWorkspace`.
    public GalerkinVisibilityWorkspace getVisibilityWorkspace() {
        return visibilityWorkspace;
    }

    /// BORROW (return): attribute `clipper`.
    public WeilerAthertonPolygonClipper getClipper() {
        return clipper;
    }

    /// BORROW (return): attribute `splitRequests`.
    public ArrayList<TriangleElement> getSplitRequests() {
        return splitRequests;
    }

    public long getShadowRays() {
        return shadowRays;
    }

    public void countShadowRay() {
        shadowRays++;
    }

    /** Links of the current refinement round whose decision is a split */
    public long getLinksToRefine() {
        return linksToRefine;
    }

    public void countLinkToRefine() {
        linksToRefine++;
    }

    public void clearLinksToRefine() {
        linksToRefine = 0;
    }

    /** The distance cell of a shadow ray (the C++ local of TriangleFormFactor.unoccluded) */
    public double[] getShadowRayDistance() {
        return shadowRayDistance;
    }

    /** The visible kernel cell (the C++ out-parameter of TriangleFormFactor.kernel) */
    public double[] getVisibleKernel() {
        return visibleKernel;
    }

    /** The source cubature nodes of a link (the C++ local array of TriangleFormFactor.createLink) */
    public Vector3Dd[] getSourceNodes() {
        return sourceNodes;
    }
}
