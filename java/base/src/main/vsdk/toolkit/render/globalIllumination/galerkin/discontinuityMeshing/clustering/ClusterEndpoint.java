package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering;

import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;

/** A borrowed cluster or triangle endpoint in a directed transport pair. Immutable. */
public final class ClusterEndpoint {
    /// ARENA: node of the `ClusterHierarchy` of the solver; released with the hierarchy.
    private final ClusterNode clusterRef;
    /// ARENA: element of the tree of its `PatchMesh`; released with the patch mesh.
    private final TriangleElement triangleRef;

    public ClusterEndpoint() {
        clusterRef = null;
        triangleRef = null;
    }

    /// ARENA: `valueRef`: node of the `ClusterHierarchy` of the solver; released with the
    /// hierarchy.
    public ClusterEndpoint(ClusterNode valueRef) {
        clusterRef = valueRef;
        triangleRef = null;
    }

    /// ARENA: `valueRef`: element of the tree of its `PatchMesh`; released with the patch mesh.
    public ClusterEndpoint(TriangleElement valueRef) {
        clusterRef = null;
        triangleRef = valueRef;
    }

    /// ARENA (return): node of the `ClusterHierarchy` of the solver; released with the hierarchy.
    public ClusterNode getCluster() {
        return clusterRef;
    }

    /// ARENA (return): element of the tree of its `PatchMesh`; released with the patch mesh.
    public TriangleElement getTriangle() {
        return triangleRef;
    }

    public int getFirstFace() {
        return clusterRef != null ? clusterRef.getFirstFace() : triangleRef.getMesh().getFaceIndex();
    }

    public int getLastFace() {
        return clusterRef != null ? clusterRef.getLastFace() : triangleRef.getMesh().getFaceIndex();
    }

    public int getNumberOfChildren() {
        if ( triangleRef != null ) {
            return triangleRef.getNumberOfChildren();
        }
        if ( clusterRef.getMesh() != null ) {
            return clusterRef.getMesh().getNumberOfRoots();
        }
        return clusterRef.getNumberOfChildren();
    }

    public ClusterEndpoint getChild(int index) {
        if ( triangleRef != null ) {
            return new ClusterEndpoint(triangleRef.getChild(index));
        }
        if ( clusterRef.getMesh() != null ) {
            return new ClusterEndpoint(clusterRef.getMesh().getRoot(index));
        }
        return new ClusterEndpoint(clusterRef.getChild(index));
    }
}
