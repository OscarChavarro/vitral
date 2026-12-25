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
    /// OWN: part of this object; released with it.
    private final ClusterNode root;
    private int numberOfClusters;
    /// ARENA: nodes of the tree of `root`; released with it; null for a face without mesh.
    private final ArrayList<ClusterNode> patchNodes;

    /// OWN (return): new subtree, or null; the caller owns it.
    private static ClusterNode buildFaces(int first, int last, ArrayList<PatchMesh> faces) {
        if ( first > last ) {
            return null;
        }
        if ( first == last ) {
            return faces.get(first) != null ? new ClusterNode(faces.get(first)) : null;
        }
        final int middle = first + (last - first) / 2;
        /// OWN: new subtree; ownership passes to the parent node or to the caller.
        final ClusterNode left = buildFaces(first, middle, faces);
        /// OWN: new subtree; ownership passes to the parent node or to the caller.
        final ClusterNode right = buildFaces(middle + 1, last, faces);
        if ( left == null ) {
            return right;
        }
        if ( right == null ) {
            return left;
        }
        /// OWN: returned to the caller.
        final ClusterNode node = new ClusterNode();
        node.addChild(left);
        node.addChild(right);
        return node;
    }

    /// BORROW: `geometriesRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    private static ClusterNode buildGeometry(GalerkinGeometryTable geometriesRef, int node, ArrayList<PatchMesh> faces) {
        if ( geometriesRef == null || node < 0 || geometriesRef.getFirstFace(node) > geometriesRef.getLastFace(node) ) {
            return null;
        }
        if ( !geometriesRef.isAggregate(node) ) {
            return buildFaces(geometriesRef.getFirstFace(node), geometriesRef.getLastFace(node), faces);
        }
        /// OWN: used only in this method, returned to the caller.
        final ClusterNode cluster = new ClusterNode();
        for ( int i = 0; i < geometriesRef.getNumberOfItems(node); i++ ) {
            /// OWN: handed to list `children`.
            final ClusterNode child = buildGeometry(geometriesRef, geometriesRef.getItem(node, i), faces);
            if ( child != null ) {
                cluster.addChild(child);
            }
        }
        if ( cluster.getNumberOfChildren() == 0 ) {
            return null;
        }
        return cluster;
    }

    /// ARENA: `nodeRef`: node of the tree of `root`; released with it.
    private void assignIds(ClusterNode nodeRef) {
        nodeRef.setId(numberOfClusters++);
        if ( nodeRef.getMesh() != null ) {
            patchNodes.set(nodeRef.getFirstFace(), nodeRef);
            nodeRef.getMesh().setClusterNode(nodeRef);
        }
        for ( int i = 0; i < nodeRef.getNumberOfChildren(); i++ ) {
            assignIds(nodeRef.getChild(i));
        }
    }

    /**
    @param geometriesRef the geometry table of the solve, or null for no clusters
    @param rootNode the node of the table the tree starts at, -1 for no clusters
    @param faces the patch mesh of each face index (null for none)
    */
    /// BORROW: `geometriesRef`: valid during the call.
    public ClusterHierarchy(GalerkinGeometryTable geometriesRef, int rootNode, ArrayList<PatchMesh> faces) {
        root = buildGeometry(geometriesRef, rootNode, faces);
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

    /// ARENA (return): node of the `ClusterHierarchy` of the solver; released with the hierarchy.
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
