import type { ColorRgb } from "../common/color/ColorRgb.js";
import { PastelColors } from "../common/color/PastelColors.js";
import type { BinarySpacePartitionElement } from "../environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.js";
import type { BinaryTreeSource } from "./BinaryTreeSource.js";

/**
Port of `vsdk.toolkit.render.BinaryTreeLayout`.

The drawing of a binary space partition (BSP) as a binary tree of boxes, in
units of the drawing (a pixel at the scale 1): the box of the root is at the
origin, and each level of the tree goes LEVEL_HEIGHT down (y grows downwards).
A box is a node of the BSP or a leaf. The child of the side 1 of a node is
drawn at its left and the one of the side 0 at its right (BinaryTreeSource).
A leaf that several nodes share has a box under each one. A child that does
not exist, or a node that already has a box, is left out.

The boxes are packed as the tidy trees of Reingold and Tilford: each subtree
is laid out alone, and the two subtrees of a node are put as near as their
contours allow, level by level, with GAP between them, the node centered over
them. A leaf near the root does not reserve its column in the levels below
it, so the levels of the leaves take the least width that keeps the order.

Each box has a color of its own, a pastel hue that goes round the circle by
the golden angle in the order of the levels (the root first, then its
children from left to right...), so that two siblings differ. A viewer of the
space can draw the children of a node with the colors of their boxes
(getChildColor).
*/
export class BinaryTreeLayout {
    public static readonly NODE_WIDTH = 44.0;
    public static readonly NODE_HEIGHT = 22.0;
    public static readonly LEAF_WIDTH = 34.0;
    public static readonly LEAF_HEIGHT = 16.0;
    public static readonly LEVEL_HEIGHT = 48.0;
    public static readonly GAP = 6.0;
    public static readonly NO_BOX = -1;

    // The boxes, in the order of the levels: the index, whether it is a leaf, its parent and where it is
    private readonly elements: number[] = [];
    private readonly leaves: boolean[] = [];
    private readonly parents: number[] = [];
    private readonly depths: number[] = [];
    private readonly boxOfNode: number[];
    private centers: number[] = [];
    private rightBoxes: number[] = [];
    private leftBoxes: number[] = [];

    /// BORROW: `tree`: valid during the call
    public constructor(tree: BinaryTreeSource) {
        this.boxOfNode = new Array<number>(tree.getNodeCount()).fill(BinaryTreeLayout.NO_BOX);
        if (!BinaryTreeLayout.exists(tree, tree.getRoot())) {
            return;
        }
        this.addBoxes(tree);
        const offsets = new Array<number>(this.elements.length).fill(0.0);
        this.contourOf(0, offsets);
        this.centers = new Array<number>(this.elements.length).fill(0.0);
        for (let box = 1; box < this.elements.length; box++) {
            this.centers[box] = this.centers[this.parents[box]!]! + offsets[box]!;
        }
    }

    /**
    The boxes of the tree in the order of the levels, from the root, the left child of each node before its right one
    */
    private addBoxes(tree: BinaryTreeSource): void {
        const rights: number[] = [];
        const lefts: number[] = [];
        this.add(tree.getRoot(), BinaryTreeLayout.NO_BOX, 0);
        for (let box = 0; box < this.elements.length; box++) {
            rights.push(BinaryTreeLayout.NO_BOX);
            lefts.push(BinaryTreeLayout.NO_BOX);
            if (this.leaves[box]) {
                continue;
            }
            for (let side = 1; side >= 0; side--) {
                const child = tree.getChild(this.elements[box]!, side);
                if (
                    !BinaryTreeLayout.exists(tree, child) ||
                    (child.isNode() && this.boxOfNode[child.getIndex()] !== BinaryTreeLayout.NO_BOX)
                ) {
                    continue;
                }
                if (side === 0) {
                    rights[box] = this.elements.length;
                } else {
                    lefts[box] = this.elements.length;
                }
                this.add(child, box, this.depths[box]! + 1);
            }
        }
        this.rightBoxes = rights;
        this.leftBoxes = lefts;
    }

    private static exists(tree: BinaryTreeSource, element: BinarySpacePartitionElement): boolean {
        return element.isLeaf() || (element.isNode() && element.getIndex() < tree.getNodeCount());
    }

    private add(element: BinarySpacePartitionElement, parent: number, depth: number): void {
        if (element.isNode()) {
            this.boxOfNode[element.getIndex()] = this.elements.length;
        }
        this.elements.push(element.getIndex());
        this.leaves.push(element.isLeaf());
        this.parents.push(parent);
        this.depths.push(depth);
    }

    /**
    Lays out the subtree of a box, and gives its contour: for each level from the one of the box, the left end and the
    right end of the subtree, relative to the center of the box
    @param offsetsRef receives the center of each child relative to the center of its parent
    */
    /// BORROW: `offsetsRef`: valid during the call
    private contourOf(box: number, offsetsRef: number[]): number[][] {
        const half = this.getWidth(box) / 2.0;
        const left = this.leftBoxes[box]!;
        const right = this.rightBoxes[box]!;
        if (left === BinaryTreeLayout.NO_BOX && right === BinaryTreeLayout.NO_BOX) {
            return [[-half], [half]];
        }
        if (left === BinaryTreeLayout.NO_BOX || right === BinaryTreeLayout.NO_BOX) {
            const only = left === BinaryTreeLayout.NO_BOX ? right : left;
            offsetsRef[only] = 0.0;
            return BinaryTreeLayout.withTop(this.contourOf(only, offsetsRef), half);
        }
        const leftContour = this.contourOf(left, offsetsRef);
        const rightContour = this.contourOf(right, offsetsRef);
        let distance = 0.0;
        const common = Math.min(leftContour[0]!.length, rightContour[0]!.length);
        for (let level = 0; level < common; level++) {
            distance = Math.max(distance, leftContour[1]![level]! - rightContour[0]![level]! + BinaryTreeLayout.GAP);
        }
        offsetsRef[left] = -distance / 2.0;
        offsetsRef[right] = distance / 2.0;

        const levels = Math.max(leftContour[0]!.length, rightContour[0]!.length);
        const merged: number[][] = [new Array<number>(levels), new Array<number>(levels)];
        for (let level = 0; level < levels; level++) {
            const hasLeft = level < leftContour[0]!.length;
            const hasRight = level < rightContour[0]!.length;
            merged[0]![level] = hasLeft
                ? leftContour[0]![level]! - distance / 2.0
                : rightContour[0]![level]! + distance / 2.0;
            merged[1]![level] = hasRight
                ? rightContour[1]![level]! + distance / 2.0
                : leftContour[1]![level]! - distance / 2.0;
        }
        return BinaryTreeLayout.withTop(merged, half);
    }

    /**
    A contour below a box of a half width, which adds the level of the box
    */
    private static withTop(below: number[][], half: number): number[][] {
        return [
            [-half, ...below[0]!],
            [half, ...below[1]!],
        ];
    }

    public getNumberOfBoxes(): number {
        return this.elements.length;
    }

    /**
    The index of the node, or of the sub sector for a leaf
    */
    public getElement(box: number): number {
        return this.elements[box]!;
    }

    public isLeaf(box: number): boolean {
        return this.leaves[box]!;
    }

    /**
    The box of the parent node, or NO_BOX for the root
    */
    public getParent(box: number): number {
        return this.parents[box]!;
    }

    public getDepth(box: number): number {
        return this.depths[box]!;
    }

    /**
    The box of a node, or NO_BOX for a node that the root does not reach
    */
    public getBoxOfNode(node: number): number {
        return node >= 0 && node < this.boxOfNode.length ? this.boxOfNode[node]! : BinaryTreeLayout.NO_BOX;
    }

    /**
    The box of a leaf (a sub sector), or NO_BOX for a leaf that no node of the drawing names
    */
    public getBoxOfLeaf(leaf: number): number {
        for (let box = 0; box < this.elements.length; box++) {
            if (this.leaves[box] && this.elements[box] === leaf) {
                return box;
            }
        }
        return BinaryTreeLayout.NO_BOX;
    }

    /**
    The box of the right child (side 0) or of the left child (side 1) of a box, or NO_BOX
    */
    public getChildBox(box: number, side: number): number {
        return side === 0 ? this.rightBoxes[box]! : this.leftBoxes[box]!;
    }

    /**
    The center of a box: x from the center of the root, y downwards from it
    */
    public getX(box: number): number {
        return this.centers[box]!;
    }

    public getY(box: number): number {
        return this.depths[box]! * BinaryTreeLayout.LEVEL_HEIGHT;
    }

    public getWidth(box: number): number {
        return this.leaves[box] ? BinaryTreeLayout.LEAF_WIDTH : BinaryTreeLayout.NODE_WIDTH;
    }

    public getHeight(box: number): number {
        return this.leaves[box] ? BinaryTreeLayout.LEAF_HEIGHT : BinaryTreeLayout.NODE_HEIGHT;
    }

    public getColor(box: number): ColorRgb {
        return BinaryTreeLayout.colorOf(box);
    }

    /**
    The color of the box of the right child (side 0) or of the left child (side 1) of a node, or null when the node
    or its child has no box
    */
    public getChildColor(node: number, side: number): ColorRgb | null {
        const box = this.getBoxOfNode(node);
        if (box === BinaryTreeLayout.NO_BOX || this.getChildBox(box, side) === BinaryTreeLayout.NO_BOX) {
            return null;
        }
        return this.getColor(this.getChildBox(box, side));
    }

    /**
    The node whose box holds a point of the drawing, or -1 for none (the boxes of the leaves give none)
    */
    public pickNode(x: number, y: number): number {
        for (let box = 0; box < this.elements.length; box++) {
            if (
                !this.leaves[box] &&
                Math.abs(x - this.getX(box)) <= BinaryTreeLayout.NODE_WIDTH / 2.0 &&
                Math.abs(y - this.getY(box)) <= BinaryTreeLayout.NODE_HEIGHT / 2.0
            ) {
                return this.elements[box]!;
            }
        }
        return -1;
    }

    /**
    The box, of a node or of a leaf, that holds a point of the drawing, or NO_BOX for none
    */
    public pickBox(x: number, y: number): number {
        for (let box = 0; box < this.elements.length; box++) {
            if (
                Math.abs(x - this.getX(box)) <= this.getWidth(box) / 2.0 &&
                Math.abs(y - this.getY(box)) <= this.getHeight(box) / 2.0
            ) {
                return box;
            }
        }
        return BinaryTreeLayout.NO_BOX;
    }

    /**
    The smallest box of the drawing that holds all the boxes: [minimum x, minimum y, maximum x, maximum y]
    */
    public calculateBounds(): number[] {
        if (this.elements.length === 0) {
            return [0.0, 0.0, 0.0, 0.0];
        }
        const bounds = [Number.MAX_VALUE, Number.MAX_VALUE, -Number.MAX_VALUE, -Number.MAX_VALUE];
        for (let box = 0; box < this.elements.length; box++) {
            bounds[0] = Math.min(bounds[0]!, this.getX(box) - this.getWidth(box) / 2.0);
            bounds[1] = Math.min(bounds[1]!, this.getY(box) - this.getHeight(box) / 2.0);
            bounds[2] = Math.max(bounds[2]!, this.getX(box) + this.getWidth(box) / 2.0);
            bounds[3] = Math.max(bounds[3]!, this.getY(box) + this.getHeight(box) / 2.0);
        }
        return bounds;
    }

    /**
    The color of the box in a place of the order of the levels: the hue goes round by the golden angle from red
    */
    public static colorOf(order: number): ColorRgb {
        return PastelColors.colorOf(0.0, order);
    }
}
