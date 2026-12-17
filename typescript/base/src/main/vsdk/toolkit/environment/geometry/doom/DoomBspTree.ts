import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { DoomBspNode } from "./DoomBspNode.js";

/**
Port of `vsdk.toolkit.environment.geometry.doom.DoomBspTree`.

The nodes of the BSP of a map arranged as a binary tree: the children of a
node (`DoomBspNode.getRightChild` and `getLeftChild`) are indexes, of another
node or, with `DoomBspNode.LEAF_FLAG`, of a leaf (a sub sector). The root is
the only node that no node names as its child; the node builders write it
last, and the engine starts there (`R_RenderBSPNode(numnodes - 1)`).

A child that names a node out of the list, or a node named by two parents,
does not change the parents already found; a list without a single root has
none (NO_NODE).
*/
export class DoomBspTree {
    public static readonly NO_NODE = -1;

    private readonly nodes: ArrayList<DoomBspNode>;
    private readonly parents: number[];
    private readonly root: number;

    public constructor(inNodes: ArrayList<DoomBspNode>) {
        this.nodes = new ArrayList<DoomBspNode>(inNodes);
        this.parents = new Array<number>(this.nodes.size()).fill(DoomBspTree.NO_NODE);
        for (let i = 0; i < this.nodes.size(); i++) {
            for (let side = 0; side < 2; side++) {
                const child = this.getChildNode(i, side);
                if (child !== DoomBspTree.NO_NODE && child !== i && this.parents[child] === DoomBspTree.NO_NODE) {
                    this.parents[child] = i;
                }
            }
        }
        let found = DoomBspTree.NO_NODE;
        let orphans = 0;
        for (let i = 0; i < this.parents.length; i++) {
            if (this.parents[i] === DoomBspTree.NO_NODE) {
                found = i;
                orphans++;
            }
        }
        this.root = orphans === 1 ? found : DoomBspTree.NO_NODE;
    }

    public getNumberOfNodes(): number {
        return this.nodes.size();
    }

    public getNode(index: number): DoomBspNode {
        return this.nodes.get(index);
    }

    /**
    The index of the root node, or NO_NODE when there is no single root (a map with one leaf has no nodes)
    */
    public getRoot(): number {
        return this.root;
    }

    /**
    The index of the node that has a node as its child, or NO_NODE for the root
    */
    public getParent(index: number): number {
        return this.parents[index]!;
    }

    /**
    The index of the node that is the right child (side 0) or the left child (side 1) of a node, or NO_NODE when that
    child is a leaf or names no node of the list
    */
    public getChildNode(index: number, side: number): number {
        const child = this.nodes.get(index).getChild(side);
        if (DoomBspNode.isLeaf(child) || child >= this.nodes.size()) {
            return DoomBspTree.NO_NODE;
        }
        return child;
    }

    /**
    The index of the node that has a leaf (a sub sector) as its child, or NO_NODE when no node names it (a map with a
    single leaf has no nodes)
    */
    public getLeafParent(leaf: number): number {
        for (let i = 0; i < this.nodes.size(); i++) {
            for (let side = 0; side < 2; side++) {
                const child = this.nodes.get(i).getChild(side);
                if (DoomBspNode.isLeaf(child) && DoomBspNode.indexOf(child) === leaf) {
                    return i;
                }
            }
        }
        return DoomBspTree.NO_NODE;
    }

    /**
    The number of nodes from the root down to a node: 0 for the root, or -1 for a node that the root does not reach
    */
    public getDepth(index: number): number {
        let depth = 0;
        let node = index;
        while (this.parents[node] !== DoomBspTree.NO_NODE && depth <= this.nodes.size()) {
            node = this.parents[node]!;
            depth++;
        }
        return node === this.root && depth <= this.nodes.size() ? depth : -1;
    }

    /**
    The nodes of the subtree of a node, the node first and then the nodes of its right child and of its left child, each
    one once
    */
    public getSubtreeNodes(index: number): ArrayList<number> {
        const found = new ArrayList<number>();
        this.walkSubtree(index, found, new ArrayList<number>());
        return found;
    }

    /**
    The leaves (sub sectors) of the subtree of a node, each one once: those of a node, the right one first, before those
    of its children
    */
    public getSubtreeLeaves(index: number): ArrayList<number> {
        const leaves = new ArrayList<number>();
        this.walkSubtree(index, new ArrayList<number>(), leaves);
        return leaves;
    }

    private walkSubtree(index: number, found: ArrayList<number>, leaves: ArrayList<number>): void {
        const visited = new Array<boolean>(this.nodes.size()).fill(false);
        const pending: number[] = [index];
        while (pending.length > 0) {
            const node = pending.pop()!;
            if (node < 0 || node >= this.nodes.size() || visited[node]) {
                continue;
            }
            visited[node] = true;
            found.add(node);
            for (let side = 0; side < 2; side++) {
                const child = this.nodes.get(node).getChild(side);
                if (DoomBspNode.isLeaf(child)) {
                    leaves.add(DoomBspNode.indexOf(child));
                }
            }
            // The left child is pushed first, so that the right one is walked first
            for (let side = 1; side >= 0; side--) {
                const child = this.nodes.get(node).getChild(side);
                if (!DoomBspNode.isLeaf(child)) {
                    pending.push(child);
                }
            }
        }
    }
}
