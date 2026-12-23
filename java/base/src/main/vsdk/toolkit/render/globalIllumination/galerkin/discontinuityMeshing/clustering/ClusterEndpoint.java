package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering;

import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;

/** A borrowed cluster or triangle endpoint in a directed transport pair. Immutable. */
public final class ClusterEndpoint {
    private final ClusterNode cluster;
    private final TriangleElement triangle;

    public ClusterEndpoint() {
        cluster = null;
        triangle = null;
    }

    public ClusterEndpoint(ClusterNode value) {
        cluster = value;
        triangle = null;
    }

    public ClusterEndpoint(TriangleElement value) {
        cluster = null;
        triangle = value;
    }

    public ClusterNode getCluster() {
        return cluster;
    }

    public TriangleElement getTriangle() {
        return triangle;
    }

    public int getFirstFace() {
        return cluster != null ? cluster.getFirstFace() : triangle.getMesh().getFaceIndex();
    }

    public int getLastFace() {
        return cluster != null ? cluster.getLastFace() : triangle.getMesh().getFaceIndex();
    }

    public int getNumberOfChildren() {
        if ( triangle != null ) {
            return triangle.getNumberOfChildren();
        }
        if ( cluster.getMesh() != null ) {
            return cluster.getMesh().getNumberOfRoots();
        }
        return cluster.getNumberOfChildren();
    }

    public ClusterEndpoint getChild(int index) {
        if ( triangle != null ) {
            return new ClusterEndpoint(triangle.getChild(index));
        }
        if ( cluster.getMesh() != null ) {
            return new ClusterEndpoint(cluster.getMesh().getRoot(index));
        }
        return new ClusterEndpoint(cluster.getChild(index));
    }
}
