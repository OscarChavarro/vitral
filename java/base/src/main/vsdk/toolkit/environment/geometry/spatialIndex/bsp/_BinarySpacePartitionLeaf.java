package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;

/**
A leaf of a `BinarySpacePartitionTree`: the part of space on the given sides of
all the planes of its branch, which is a convex cell. The box can be larger
than the cell.
Immutable value.
*/
final class _BinarySpacePartitionLeaf {
    private final AxisAlignedBoundingBox bounds;

    _BinarySpacePartitionLeaf(AxisAlignedBoundingBox bounds)
    {
        this.bounds = bounds;
    }

    AxisAlignedBoundingBox getBounds()
    {
        return bounds;
    }
}
