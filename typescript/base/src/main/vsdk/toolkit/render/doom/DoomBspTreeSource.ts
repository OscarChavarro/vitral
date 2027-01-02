import { DoomBspNode } from "../../environment/geometry/doom/DoomBspNode.js";
import { DoomBspTree } from "../../environment/geometry/doom/DoomBspTree.js";
import { BinarySpacePartitionElement } from "../../environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.js";
import type { BinaryTreeSource } from "../BinaryTreeSource.js";

/**
Port of `vsdk.toolkit.render.doom.DoomBspTreeSource`.

The BSP of a map of the Doom engine as a tree to draw: its leaves are the sub
sectors, the right child of a node is at its right and the left one at its
left.
*/
export class DoomBspTreeSource implements BinaryTreeSource {
    /// BORROW: valid while the source is used
    private readonly tree: DoomBspTree;

    /// BORROW: `inTree`: valid while the source is used
    public constructor(inTree: DoomBspTree) {
        this.tree = inTree;
    }

    public getNodeCount(): number {
        return this.tree.getNumberOfNodes();
    }

    public getRoot(): BinarySpacePartitionElement {
        return this.tree.getRoot() === DoomBspTree.NO_NODE
            ? new BinarySpacePartitionElement()
            : BinarySpacePartitionElement.ofNode(this.tree.getRoot());
    }

    public getChild(node: number, side: number): BinarySpacePartitionElement {
        const child = this.tree.getNode(node).getChild(side);
        const index = DoomBspNode.indexOf(child);
        return DoomBspNode.isLeaf(child)
            ? BinarySpacePartitionElement.ofLeaf(index)
            : BinarySpacePartitionElement.ofNode(index);
    }
}
