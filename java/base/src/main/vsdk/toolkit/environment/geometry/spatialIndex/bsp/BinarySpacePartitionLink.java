package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
A part of the boundary between two leaves of a `BinarySpacePartitionTree`: a
convex polygon in the plane of a node, with one leaf at each side. All of it is
open, or the same polygons of the scene cover all of it.
It does not change after it is made.
*/
public final class BinarySpacePartitionLink {
    private final ArrayList<Vector3Dd> corners;
    private final int nodeIndex;
    private final int frontLeaf;
    private final int backLeaf;
    private final ArrayList<Integer> polygons;

    /**
    @param corners counterclockwise for who looks from the front of the plane
    @param nodeIndex the node whose plane has it: several nodes can have the same plane
    @param polygons the ones that cover it, from the lowest index
    */
    public BinarySpacePartitionLink(ArrayList<Vector3Dd> corners, int nodeIndex, int frontLeaf, int backLeaf,
        ArrayList<Integer> polygons)
    {
        this.corners = corners;
        this.nodeIndex = nodeIndex;
        this.frontLeaf = frontLeaf;
        this.backLeaf = backLeaf;
        this.polygons = polygons;
    }

    /** Only to be read, as the polygons */
    public ArrayList<Vector3Dd> getCorners()
    {
        return corners;
    }

    public int getNodeIndex()
    {
        return nodeIndex;
    }

    /** @param side 0 for the leaf at the front of the plane, 1 for the one at its back */
    public int getLeaf(int side)
    {
        return side == 0 ? frontLeaf : backLeaf;
    }

    /** The leaf at the other side, for who is in one of the two */
    public int getOtherLeaf(int leaf)
    {
        return leaf == frontLeaf ? backLeaf : frontLeaf;
    }

    public ArrayList<Integer> getPolygons()
    {
        return polygons;
    }

    /** No polygon covers it */
    public boolean isOpen()
    {
        return polygons.isEmpty();
    }
}
