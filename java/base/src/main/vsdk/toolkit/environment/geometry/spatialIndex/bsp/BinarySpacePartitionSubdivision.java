package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;

/**
The space that some polygons divide, until none of them crosses a cell: the
tree, and which polygons are on the walls of each one of its leaves. The
polygons are of the program, which names them by their place in its list.
It does not change after it is made.
*/
public final class BinarySpacePartitionSubdivision {
    /// OWN: released with it
    private final BinarySpacePartitionTree tree;
    private final double tolerance;
    private final ArrayList<Integer> polygonPlanes;
    private final ArrayList<ArrayList<Integer>> leafPolygons;

    /**
    @param tree already finished
    @param polygonPlanes for each polygon, the index of its plane in the tree
    @param leafPolygons for each leaf, its polygons, from the lowest index
    */
    public BinarySpacePartitionSubdivision(BinarySpacePartitionTree tree, double tolerance,
        ArrayList<Integer> polygonPlanes, ArrayList<ArrayList<Integer>> leafPolygons)
    {
        this.tree = tree;
        this.tolerance = tolerance;
        this.polygonPlanes = polygonPlanes;
        this.leafPolygons = leafPolygons;
    }

    public BinarySpacePartitionTree getTree()
    {
        return tree;
    }

    /** The one of the cells: what is nearer than it to a plane is on the plane */
    public double getTolerance()
    {
        return tolerance;
    }

    public int getPolygonCount()
    {
        return polygonPlanes.size();
    }

    /** The plane of a polygon, by its index in the tree. Its front can be at any side of the polygon */
    public int getPlaneIndexOf(int polygon)
    {
        return polygonPlanes.get(polygon);
    }

    /** The polygons that have a part in the walls of a leaf: only to be read */
    public ArrayList<Integer> getPolygonsOf(int leaf)
    {
        return leafPolygons.get(leaf);
    }

    public BinarySpacePartitionCell makeCell(int leaf)
    {
        return BinarySpacePartitionCell.ofElement(tree, BinarySpacePartitionElement.ofLeaf(leaf), tolerance);
    }

    /** The nodes from the root to the leaf that is the farthest from it */
    public int getDepth()
    {
        int deepest = 0;
        for ( int i = 0; i < tree.getLeafCount(); i++ ) {
            int depth = 0;
            BinarySpacePartitionElement node = tree.getParent(BinarySpacePartitionElement.ofLeaf(i));
            while ( !node.isNone() ) {
                depth++;
                node = tree.getParent(node);
            }
            deepest = Math.max(deepest, depth);
        }
        return deepest;
    }
}
