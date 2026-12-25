package vsdk.toolkit.environment.geometry.surface;

import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.RayQueryWorkspace;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.BinnedSahLeafVisitor;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;

/**
Closest hit over the meshes of a group: the leaf test of the top level
hierarchy and, called for every mesh in order, the linear loop. Keeps the
first (lowest index) mesh among equal distances, as the linear loop does.

Reused through a `RayQueryWorkspace`: `reset` starts the query of a
`TriangleMeshGroup`, whose meshes are queried with the same workspace.
*/
public final class TriangleMeshGroupClosestHit implements BinnedSahLeafVisitor {
    private ArrayList<TriangleMesh> meshes;
    private Ray ray;
    /// BORROW: workspace of the calling thread, may be null; valid during the query.
    private RayQueryWorkspace workspaceRef;
    /// OWN: part of this object; released with it.
    private final RayHit meshHit;
    private final int[] triangle;
    private final RayHit bestHit;
    private boolean hasBestHit;
    private int bestMesh;
    private int bestTriangle;

    public TriangleMeshGroupClosestHit()
    {
        meshes = null;
        ray = null;
        workspaceRef = null;
        meshHit = new RayHit();
        triangle = new int[1];
        bestHit = new RayHit();
        hasBestHit = false;
        bestMesh = -1;
        bestTriangle = -1;
    }

    /**
    Starts a query.
    @param inWorkspaceRef scratch the meshes are queried with, or null
    */
    /// BORROW: `inWorkspaceRef`: kept in attribute `workspaceRef` (see its owner).
    public void reset(ArrayList<TriangleMesh> inMeshes, Ray inRay,
        RayQueryWorkspace inWorkspaceRef)
    {
        meshes = inMeshes;
        ray = inRay;
        workspaceRef = inWorkspaceRef;
        clearBest();
    }

    /** Forgets the best hit (the query restarts with the linear loop) */
    public void clearBest()
    {
        hasBestHit = false;
        bestMesh = -1;
        bestTriangle = -1;
    }

    public boolean hasBestHit()
    {
        return hasBestHit;
    }

    /// BORROW (return): attribute `bestHit`.
    public RayHit getBestHit()
    {
        return bestHit;
    }

    public int getBestMesh()
    {
        return bestMesh;
    }

    public int getBestTriangle()
    {
        return bestTriangle;
    }

    @Override
    public void visit(int mesh, double[] inOutBestT)
    {
        meshHit.setStoreRay(true);
        meshHit.reset(RayHit.DETAIL_ALL);
        triangle[0] = -1;
        if ( !meshes.get(mesh).doIntersectionFirstHit(ray, meshHit, triangle, workspaceRef) || meshHit.getRay() == null ) {
            return;
        }
        final double t = meshHit.getRay().getT();
        if ( t < inOutBestT[0] || (t == inOutBestT[0] && hasBestHit && mesh < bestMesh) ) {
            inOutBestT[0] = t;
            bestHit.clone(meshHit);
            bestMesh = mesh;
            bestTriangle = triangle[0];
            hasBestHit = true;
        }
    }
}
