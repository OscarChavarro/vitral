import type { AxisAlignedBoundingBox } from "../../boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import type { BinarySpacePartitionElement } from "./BinarySpacePartitionElement.js";

/**
A node of a `BinarySpacePartitionTree`: a plane, by its index, what is on each
one of its sides, and a box around all of it.
Immutable value.
*/
export class _BinarySpacePartitionNode {
    private readonly planeIndex: number;
    private readonly children: readonly BinarySpacePartitionElement[];
    private readonly bounds: AxisAlignedBoundingBox;

    public constructor(
        planeIndex: number,
        front: BinarySpacePartitionElement,
        back: BinarySpacePartitionElement,
        bounds: AxisAlignedBoundingBox,
    ) {
        this.planeIndex = planeIndex;
        this.children = [front, back];
        this.bounds = bounds;
    }

    public getPlaneIndex(): number {
        return this.planeIndex;
    }

    /** @param side 0 for the front of the plane, 1 for its back */
    public getChild(side: number): BinarySpacePartitionElement {
        return this.children[side]!;
    }

    public getBounds(): AxisAlignedBoundingBox {
        return this.bounds;
    }
}
