package vsdk.toolkit.environment.geometry.surface;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Node of the bounding sphere tree of an adaptively subdivided Bezier patch:
a leaf holds the four corners of a flat piece, an interior node the indices
of its two or four children in the tree's node list.
*/
public class SubdividedBezierPatchNode {
    private boolean leaf;
    private Vector3Dd center;
    private double radiusSquared;
    private Vector3Dd[] corners = new Vector3Dd[4];
    private long[] children = new long[4];
    private int childCount;

    public SubdividedBezierPatchNode()
    {
        leaf = true; center = new Vector3Dd(); radiusSquared = 0; childCount = 0;
        for (int i = 0; i < 4; i++) corners[i] = new Vector3Dd();
        for (int i = 0; i < 4; i++) children[i] = -1;
    }

    /** cpp copy constructor. */
    public SubdividedBezierPatchNode(SubdividedBezierPatchNode other)
    {
        leaf = other.leaf; center = other.center; radiusSquared = other.radiusSquared;
        childCount = other.childCount;
        System.arraycopy(other.corners, 0, corners, 0, 4);
        System.arraycopy(other.children, 0, children, 0, 4);
    }

    public boolean isLeaf()
    {
        return leaf;
    }

    public void setLeaf(boolean value)
    {
        leaf = value;
    }

    public Vector3Dd getCenter()
    {
        return center;
    }

    public void setCenter(Vector3Dd value)
    {
        center = value;
    }

    public double getRadiusSquared()
    {
        return radiusSquared;
    }

    public void setRadiusSquared(double value)
    {
        radiusSquared = value;
    }

    /// BORROW (return): attribute `corners`.
    public Vector3Dd[] getCorners()
    {
        return corners;
    }

    /// BORROW (return): attribute `children`.
    public long[] getChildren()
    {
        return children;
    }

    public int getChildCount()
    {
        return childCount;
    }

    public void setChildCount(int value)
    {
        childCount = value;
    }
}
