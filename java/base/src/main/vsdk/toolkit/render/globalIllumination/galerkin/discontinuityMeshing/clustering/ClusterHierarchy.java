package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryTable;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;

/**
Cluster tree follows the scene hierarchy (the aggregate nodes of a
GalerkinGeometryTable, from a root node); the faces of the other nodes use
median splits.
*/
public final class ClusterHierarchy {
    private final ClusterNode root;
    private int numberOfClusters;
    private final ArrayList<ClusterNode> patchNodes;

    private static ClusterNode buildFaces(int first, int last, ArrayList<PatchMesh> faces) {
        if ( first > last ) {
            return null;
        }
        if ( first == last ) {
            return faces.get(first) != null ? new ClusterNode(faces.get(first)) : null;
        }
        final int middle = first + (last - first) / 2;
        final ClusterNode left = buildFaces(first, middle, faces);
        final ClusterNode right = buildFaces(middle + 1, last, faces);
        if ( left == null ) {
            return right;
        }
        if ( right == null ) {
            return left;
        }
        final ClusterNode node = new ClusterNode();
        node.addChild(left);
        node.addChild(right);
        return node;
    }

    private static ClusterNode buildGeometry(GalerkinGeometryTable geometries, int node, ArrayList<PatchMesh> faces) {
        if ( geometries == null || node < 0 || geometries.getFirstFace(node) > geometries.getLastFace(node) ) {
            return null;
        }
        if ( !geometries.isAggregate(node) ) {
            return buildFaces(geometries.getFirstFace(node), geometries.getLastFace(node), faces);
        }
        final ClusterNode cluster = new ClusterNode();
        for ( int i = 0; i < geometries.getNumberOfItems(node); i++ ) {
            final ClusterNode child = buildGeometry(geometries, geometries.getItem(node, i), faces);
            if ( child != null ) {
                cluster.addChild(child);
            }
        }
        if ( cluster.getNumberOfChildren() == 0 ) {
            return null;
        }
        return cluster;
    }

    private void assignIds(ClusterNode node) {
        node.setId(numberOfClusters++);
        if ( node.getMesh() != null ) {
            patchNodes.set(node.getFirstFace(), node);
            node.getMesh().setClusterNode(node);
        }
        for ( int i = 0; i < node.getNumberOfChildren(); i++ ) {
            assignIds(node.getChild(i));
        }
    }

    /**
    @param geometries the geometry table of the solve, or null for no clusters
    @param rootNode the node of the table the tree starts at, -1 for no clusters
    @param faces the patch mesh of each face index (null for none)
    */
    public ClusterHierarchy(GalerkinGeometryTable geometries, int rootNode, ArrayList<PatchMesh> faces) {
        root = buildGeometry(geometries, rootNode, faces);
        numberOfClusters = 0;
        patchNodes = new ArrayList<>();
        for ( int i = 0; i < faces.size(); i++ ) {
            patchNodes.add(null);
        }
        if ( root != null ) {
            root.finish();
            assignIds(root);
            root.updateRadiance();
        }
    }

    /** The counterpart of the C++ destructor: unbinds the meshes from their nodes */
    public void destroy() {
        if ( root != null ) {
            root.destroy();
        }
    }

    public ClusterNode getRoot() {
        return root;
    }

    public int getNumberOfClusters() {
        return numberOfClusters;
    }

    public void updateRadiance() {
        if ( root != null ) {
            root.updateRadiance();
        }
    }

    /** See ClusterNode.markDiscontinuities; call once after the discontinuity location */
    public void markDiscontinuities() {
        if ( root != null ) {
            root.markDiscontinuities();
        }
    }

    public void pushReceived() {
        if ( root != null ) {
            root.pushReceived(new ColorRgb());
        }
    }

    public ColorRgb getReceivedForFace(int faceIndex) {
        if ( faceIndex < 0 || faceIndex >= patchNodes.size() || patchNodes.get(faceIndex) == null ) {
            return new ColorRgb();
        }
        return patchNodes.get(faceIndex).getAccumulatedReceived();
    }
}
