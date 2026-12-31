import type { AxisAlignedBoundingBox } from "../../boundingVolumeHierarchy/AxisAlignedBoundingBox.js";

/**
A leaf of a `BinarySpacePartitionTree`: the part of space on the given sides of
all the planes of its branch, which is a convex cell. The box can be larger
than the cell.
Immutable value.
*/
export class _BinarySpacePartitionLeaf {
    private readonly bounds: AxisAlignedBoundingBox;

    public constructor(bounds: AxisAlignedBoundingBox) {
        this.bounds = bounds;
    }

    public getBounds(): AxisAlignedBoundingBox {
        return this.bounds;
    }
}
