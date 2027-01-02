import { BinarySpacePartitionElement } from "../environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.js";
import type { BinarySpacePartitionTree } from "../environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.js";
import type { BinaryTreeSource } from "./BinaryTreeSource.js";

/**
Port of `vsdk.toolkit.render.BinarySpacePartitionTreeSource`.

A `BinarySpacePartitionTree`, or the branch of one of its elements, as a tree
to draw. The child in front of the plane of a node is at its right, and the one
behind it at its left.
*/
export class BinarySpacePartitionTreeSource implements BinaryTreeSource {
    /// BORROW: valid while the source is used
    private readonly tree: BinarySpacePartitionTree;
    private readonly root: BinarySpacePartitionElement;

    /**
    @param inRoot the root of another tree of the partition, or the top of a branch; without it, the root of the first
    tree
    */
    /// BORROW: `inTree`: valid while the source is used
    public constructor(inTree: BinarySpacePartitionTree, inRoot: BinarySpacePartitionElement = inTree.getRoot()) {
        this.tree = inTree;
        this.root = inRoot;
    }

    public getNodeCount(): number {
        return this.tree.getNodeCount();
    }

    public getRoot(): BinarySpacePartitionElement {
        return this.root;
    }

    public getChild(node: number, side: number): BinarySpacePartitionElement {
        return this.tree.getChild(BinarySpacePartitionElement.ofNode(node), side);
    }
}
