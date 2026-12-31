package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;

/**
A node of a `BinarySpacePartitionTree`: a plane, by its index, what is on each
one of its sides, and a box around all of it.
Immutable value.
*/
final class _BinarySpacePartitionNode {
    private final int planeIndex;
    private final BinarySpacePartitionElement[] children;
    private final AxisAlignedBoundingBox bounds;

    _BinarySpacePartitionNode(int planeIndex, BinarySpacePartitionElement front,
        BinarySpacePartitionElement back, AxisAlignedBoundingBox bounds)
    {
        this.planeIndex = planeIndex;
        children = new BinarySpacePartitionElement[] {front, back};
        this.bounds = bounds;
    }

    int getPlaneIndex()
    {
        return planeIndex;
    }

    /** @param side 0 for the front of the plane, 1 for its back */
    BinarySpacePartitionElement getChild(int side)
    {
        return children[side];
    }

    AxisAlignedBoundingBox getBounds()
    {
        return bounds;
    }
}
