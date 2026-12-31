import { IllegalArgumentException } from "../../../../../../java/lang/IllegalArgumentException.js";
import { IllegalStateException } from "../../../../../../java/lang/IllegalStateException.js";
import { String as JavaString } from "../../../../../../java/lang/String.js";
import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import type { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { AxisAlignedBoundingBox } from "../../boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { InfinitePlane } from "../../surface/InfinitePlane.js";
import { BinarySpacePartitionElement } from "./BinarySpacePartitionElement.js";
import { _BinarySpacePartitionLeaf } from "./_BinarySpacePartitionLeaf.js";
import { _BinarySpacePartitionNode } from "./_BinarySpacePartitionNode.js";

/**
A binary space partition (BSP): each node splits space with a plane, and each
leaf is a convex cell, the part of space that no plane splits. This class is
the whole interface of the partition: a program names its nodes and leaves
with `BinarySpacePartitionElement`, and never uses the classes that hold them.

It has geometry alone. What a program knows of a node or of a leaf is in tables
of the program, by the index of the element.

The front of a plane is the side its normal points to. As the half-space of
`InfinitePlane` includes its border, a point on a plane is behind it, and a box
that only touches a plane is on the side where the box is.

The same planes and leaves can have several trees, one for each rigid part of a
scene. The root of each one is an element without parent; the first tree starts
in the node 0, and the program keeps the roots of the others.

A leaf can be shared by several nodes, as when a program has only one for all
its solid space. Then it is not a convex cell but their union, and only one of
its nodes is its parent.

To make one, add its planes, nodes and leaves, in any order, and call `finish`.
After it, the tree does not change, and several threads can read it.
*/
export class BinarySpacePartitionTree {
    /** Bits of the sides of a plane that a box touches */
    public static readonly FRONT = 1;
    public static readonly BACK = 2;

    /// OWN: its copies of the planes; released with it
    private readonly planes: ArrayList<InfinitePlane>;
    private readonly nodes: ArrayList<_BinarySpacePartitionNode>;
    private readonly leaves: ArrayList<_BinarySpacePartitionLeaf>;
    private readonly nodeParents: ArrayList<BinarySpacePartitionElement>;
    private readonly leafParents: ArrayList<BinarySpacePartitionElement>;
    private finished: boolean;

    public constructor() {
        this.planes = new ArrayList<InfinitePlane>();
        this.nodes = new ArrayList<_BinarySpacePartitionNode>();
        this.leaves = new ArrayList<_BinarySpacePartitionLeaf>();
        this.nodeParents = new ArrayList<BinarySpacePartitionElement>();
        this.leafParents = new ArrayList<BinarySpacePartitionElement>();
        this.finished = false;
    }

    private checkNotFinished(): void {
        if (this.finished) {
            throw new IllegalStateException("The binary space partition is finished");
        }
    }

    // Construction. Each one gives the index of what it adds
    /**
    The tree keeps a copy of the plane.
    @throws IllegalStateException if the tree is finished, as the next two
    */
    public addPlane(plane: InfinitePlane): number {
        this.checkNotFinished();
        this.planes.add(new InfinitePlane(plane));
        return this.getPlaneCount() - 1;
    }

    public addNode(
        planeIndex: number,
        front: BinarySpacePartitionElement,
        back: BinarySpacePartitionElement,
        bounds: AxisAlignedBoundingBox,
    ): number {
        this.checkNotFinished();
        this.nodes.add(new _BinarySpacePartitionNode(planeIndex, front, back, bounds));
        this.nodeParents.add(new BinarySpacePartitionElement());
        return this.getNodeCount() - 1;
    }

    public addLeaf(bounds: AxisAlignedBoundingBox): number {
        this.checkNotFinished();
        this.leaves.add(new _BinarySpacePartitionLeaf(bounds));
        this.leafParents.add(new BinarySpacePartitionElement());
        return this.getLeafCount() - 1;
    }

    /**
    @throws IllegalArgumentException if there are no leaves, if an index does
    not exist, if a node is the child of two nodes, if the node 0 is not a
    root, or if some nodes are in no tree, because they form a cycle. A
    partition that is rejected cannot be used nor repaired
    */
    public finish(): void {
        this.checkNotFinished();
        if (this.leaves.isEmpty()) {
            throw new IllegalArgumentException("A binary space partition needs at least one leaf");
        }
        for (let i = 0; i < this.getNodeCount(); i++) {
            const planeIndex = this.nodes.get(i).getPlaneIndex();
            if (planeIndex < 0 || planeIndex >= this.getPlaneCount()) {
                throw new IllegalArgumentException(
                    JavaString.format(
                        "The node %d has the plane %d, of %d",
                        i,
                        planeIndex,
                        this.getPlaneCount(),
                    ).toString(),
                );
            }
            this.setParent(this.nodes.get(i).getChild(0), i);
            this.setParent(this.nodes.get(i).getChild(1), i);
        }
        this.checkRoots();
        this.finished = true;
    }

    private checkRoots(): void {
        // All the nodes below the ones without a parent: those of a cycle are not
        const reached = new ArrayList<number>(this.getNodeCount());
        for (let i = 0; i < this.getNodeCount(); i++) {
            if (this.nodeParents.get(i).isNone()) {
                reached.add(i);
            }
        }
        if (this.getNodeCount() > 0 && !this.nodeParents.get(0).isNone()) {
            throw new IllegalArgumentException("The node 0 is not the root of a tree");
        }
        for (let i = 0; i < reached.size(); i++) {
            for (let side = 0; side < 2; side++) {
                const child = this.nodes.get(reached.get(i)).getChild(side);
                if (child.isNode()) {
                    reached.add(child.getIndex());
                }
            }
        }
        if (reached.size() !== this.getNodeCount()) {
            throw new IllegalArgumentException("Some nodes are in no tree: they form a cycle");
        }
    }

    private setParent(child: BinarySpacePartitionElement, parentIndex: number): void {
        const count = child.isLeaf() ? this.getLeafCount() : this.getNodeCount();
        if (child.isNone() || child.getIndex() >= count) {
            throw new IllegalArgumentException(
                JavaString.format("The node %d has a child that does not exist", parentIndex).toString(),
            );
        }
        if (child.isLeaf()) {
            this.leafParents.set(child.getIndex(), BinarySpacePartitionElement.ofNode(parentIndex));
            return;
        }
        if (!this.getParent(child).isNone()) {
            throw new IllegalArgumentException(
                JavaString.format("The node %d is the child of two nodes", child.getIndex()).toString(),
            );
        }
        this.nodeParents.set(child.getIndex(), BinarySpacePartitionElement.ofNode(parentIndex));
    }

    public getPlaneCount(): number {
        return this.planes.size();
    }

    public getNodeCount(): number {
        return this.nodes.size();
    }

    public getLeafCount(): number {
        return this.leaves.size();
    }

    // Planes
    /** The plane of the tree itself, only to read it */
    public getPlane(index: number): InfinitePlane {
        return this.planes.get(index);
    }

    /** The index of the plane that splits a node. Several nodes can have the same one */
    public getPlaneIndexOf(node: BinarySpacePartitionElement): number {
        return this.nodes.get(node.getIndex()).getPlaneIndex();
    }

    public getPlaneOf(node: BinarySpacePartitionElement): InfinitePlane {
        return this.planes.get(this.getPlaneIndexOf(node));
    }

    // Structure
    /** The root of the first tree: the node 0, or the leaf 0 if there are no nodes */
    public getRoot(): BinarySpacePartitionElement {
        return this.nodes.isEmpty() ? BinarySpacePartitionElement.ofLeaf(0) : BinarySpacePartitionElement.ofNode(0);
    }

    /** @param side 0 for the front of the plane of the node, 1 for its back */
    public getChild(node: BinarySpacePartitionElement, side: number): BinarySpacePartitionElement {
        return this.nodes.get(node.getIndex()).getChild(side);
    }

    /**
    The node above an element, or no element for a root. A leaf that several
    nodes share, as one for all the solid space, has the last of them.
    */
    public getParent(element: BinarySpacePartitionElement): BinarySpacePartitionElement {
        return element.isLeaf() ? this.leafParents.get(element.getIndex()) : this.nodeParents.get(element.getIndex());
    }

    public getBounds(element: BinarySpacePartitionElement): AxisAlignedBoundingBox {
        return element.isLeaf()
            ? this.leaves.get(element.getIndex()).getBounds()
            : this.nodes.get(element.getIndex()).getBounds();
    }

    // Queries
    /** The sides of the plane of a node where a box is: `FRONT`, `BACK`, or both */
    public getSidesOfBox(node: BinarySpacePartitionElement, box: AxisAlignedBoundingBox): number {
        const plane = this.getPlaneOf(node);
        const normal = plane.getCoefficients();
        const constant = plane.getConstantCoefficient();
        if (box.isBehindPlane(normal.multiply(-1), -constant)) {
            return BinarySpacePartitionTree.FRONT;
        }
        return box.isBehindPlane(normal, constant)
            ? BinarySpacePartitionTree.BACK
            : BinarySpacePartitionTree.FRONT | BinarySpacePartitionTree.BACK;
    }

    /**
    The index of the leaf of a point, in the branch that starts in `start`;
    without it, in the first tree
    */
    public findLeaf(point: Vector3Dd, start: BinarySpacePartitionElement = this.getRoot()): number {
        let element = start;
        while (!element.isLeaf()) {
            element = this.getChild(element, this.getPlaneOf(element).pointDistance(point) > 0 ? 0 : 1);
        }
        return element.getIndex();
    }
}
