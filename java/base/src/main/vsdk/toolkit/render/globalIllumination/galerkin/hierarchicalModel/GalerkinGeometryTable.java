package vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel;

import java.util.ArrayList;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;

/**
The geometry hierarchies of a Galerkin solve, as plain data: a table of nodes,
each one either an aggregate of other nodes (its children) or a primitive
holding a list of faces (face indices of the GalerkinFaceTable), see
GalerkinGeometryNodeKind. Every node has a bounding box, when it is bounded,
and the interval of the face indices below it (first > last when empty).

Two forests are described:
- the cluster hierarchy, whose root (getClusterRoot) gives the cluster
  elements of the solve and whose top-level nodes (the children of the root,
  or the root itself when it is a primitive) are the occluder candidates of a
  visibility test against the whole scene (getClusterWorld)
- the scene hierarchy (getSceneWorld), the geometries as the scene was
  modelled, whose primitives give the faces in modelling order to the
  initial linking without clusters

The caller fills the table before the solve (addNode, then setItems once per
node) and empties it after (clear); the solver only reads it.
*/
public final class GalerkinGeometryTable {
    private final ArrayList<GalerkinGeometryNodeKind> kind;
    private final ArrayList<Boolean> bounded;
    private final ArrayList<AxisAlignedBoundingBox> bounds;
    private final ArrayList<Integer> firstFace;
    private final ArrayList<Integer> lastFace;
    private final ArrayList<Integer> firstItem; // Of the node in items
    private final ArrayList<Integer> numberOfItems;
    private final ArrayList<Integer> items; // Children (aggregate) or faces (primitive) of every node, contiguous per node
    private final ArrayList<Integer> clusterWorld;
    private final ArrayList<Integer> sceneWorld;
    private int clusterRoot;

    public GalerkinGeometryTable() {
        kind = new ArrayList<>();
        bounded = new ArrayList<>();
        bounds = new ArrayList<>();
        firstFace = new ArrayList<>();
        lastFace = new ArrayList<>();
        firstItem = new ArrayList<>();
        numberOfItems = new ArrayList<>();
        items = new ArrayList<>();
        clusterWorld = new ArrayList<>();
        sceneWorld = new ArrayList<>();
        clusterRoot = -1;
    }

    /** Adds a node without items and returns its index */
    public int addNode(
        GalerkinGeometryNodeKind inKind,
        boolean inBounded,
        AxisAlignedBoundingBox inBounds,
        int inFirstFace,
        int inLastFace)
    {
        final int node = kind.size();
        kind.add(inKind);
        bounded.add(inBounded);
        bounds.add(inBounds);
        firstFace.add(inFirstFace);
        lastFace.add(inLastFace);
        firstItem.add(items.size());
        numberOfItems.add(0);
        return node;
    }

    /** Sets the children (aggregate) or faces (primitive) of a node, once */
    public void setItems(int node, ArrayList<Integer> nodeItems) {
        if ( numberOfItems.get(node) != 0 ) {
            Logger.reportMessage("GalerkinGeometryTable", Logger.FATAL_ERROR, "setItems", "The items of a node are set once");
        }
        firstItem.set(node, items.size());
        numberOfItems.set(node, nodeItems.size());
        for ( int i = 0; i < nodeItems.size(); i++ ) {
            items.add(nodeItems.get(i));
        }
    }

    /**
    Sets the root of the cluster hierarchy; its top-level nodes are the children
    of the root, or the root itself when it is a primitive
    */
    public void setClusterRoot(int node) {
        clusterRoot = node;
        clusterWorld.clear();
        if ( node < 0 ) {
            return;
        }
        if ( isAggregate(node) ) {
            for ( int i = 0; i < getNumberOfItems(node); i++ ) {
                clusterWorld.add(getItem(node, i));
            }
        } else {
            clusterWorld.add(node);
        }
    }

    public void addToSceneWorld(int node) {
        sceneWorld.add(node);
    }

    /** Removes every node */
    public void clear() {
        kind.clear();
        bounded.clear();
        bounds.clear();
        firstFace.clear();
        lastFace.clear();
        firstItem.clear();
        numberOfItems.clear();
        items.clear();
        clusterWorld.clear();
        sceneWorld.clear();
        clusterRoot = -1;
    }

    public int getNumberOfNodes() {
        return kind.size();
    }

    public GalerkinGeometryNodeKind getKind(int node) {
        return kind.get(node);
    }

    public boolean isAggregate(int node) {
        return kind.get(node) == GalerkinGeometryNodeKind.AGGREGATE;
    }

    public boolean isBounded(int node) {
        return bounded.get(node);
    }

    public AxisAlignedBoundingBox getBounds(int node) {
        return bounds.get(node);
    }

    public int getFirstFace(int node) {
        return firstFace.get(node);
    }

    public int getLastFace(int node) {
        return lastFace.get(node);
    }

    public int getNumberOfItems(int node) {
        return numberOfItems.get(node);
    }

    /** The k-th child (aggregate) or face (primitive) of the node */
    public int getItem(int node, int k) {
        return items.get(firstItem.get(node) + k);
    }

    /** The root of the cluster hierarchy, or -1 */
    public int getClusterRoot() {
        return clusterRoot;
    }

    /** The top-level nodes of the cluster hierarchy */
    public ArrayList<Integer> getClusterWorld() {
        return clusterWorld;
    }

    /** The top-level nodes of the scene hierarchy */
    public ArrayList<Integer> getSceneWorld() {
        return sceneWorld;
    }
}
