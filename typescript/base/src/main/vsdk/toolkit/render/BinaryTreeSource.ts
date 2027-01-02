import type { BinarySpacePartitionElement } from "../environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.js";

/**
Port of `vsdk.toolkit.render.BinaryTreeSource`.

A binary space partition as `BinaryTreeLayout` needs it to draw it: its nodes
and its leaves are named by their indexes. Each kind of tree has a class that
gives it: `BinarySpacePartitionTreeSource`, `DoomBspTreeSource`.

The tree can come from a damaged file: a child can be no element, a node that
does not exist, or a node that another one already has.
*/
export interface BinaryTreeSource {
    getNodeCount(): number;

    /** The root of the drawing: a node, a leaf that is the whole tree, or no element for an empty drawing */
    getRoot(): BinarySpacePartitionElement;

    /** @param side 0 for the child drawn at the right of the node, 1 for the one at its left */
    getChild(node: number, side: number): BinarySpacePartitionElement;
}
