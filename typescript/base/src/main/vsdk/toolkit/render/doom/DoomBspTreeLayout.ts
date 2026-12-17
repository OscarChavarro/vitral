import { ColorRgb } from "../../common/color/ColorRgb.js";
import { DoomBspNode } from "../../environment/geometry/doom/DoomBspNode.js";
import { DoomBspTree } from "../../environment/geometry/doom/DoomBspTree.js";

/**
Port of `vsdk.toolkit.render.doom.DoomBspTreeLayout`.

The drawing of the BSP of a map of the Doom engine (DoomBspTree) as a binary
tree of boxes, in units of the drawing (a pixel at the scale 1): the box of
the root is at the origin, and each level of the tree goes LEVEL_HEIGHT down
(y grows downwards). A box is a node of the BSP or a leaf, which is a sub
sector that a node has as a child. The left child of a node is drawn at its
left and the right child at its right.

The boxes are packed as the tidy trees of Reingold and Tilford: each subtree
is laid out alone, and the two subtrees of a node are put as near as their
contours allow, level by level, with GAP between them, the node centered over
them. A leaf near the root does not reserve its column in the levels below
it, so the levels of the leaves take the least width that keeps the order.

Each box has a color of its own, a pastel hue that goes round the circle by
the golden angle in the order of the levels (the root first, then its
children from left to right...), so that two siblings differ. The viewers of
the map draw the box of the children of a node (its `rightBounds` and its
`leftBounds`) with the colors of their boxes (getChildColor).
*/
export class DoomBspTreeLayout {
    public static readonly NODE_WIDTH = 44.0;
    public static readonly NODE_HEIGHT = 22.0;
    public static readonly LEAF_WIDTH = 34.0;
    public static readonly LEAF_HEIGHT = 16.0;
    public static readonly LEVEL_HEIGHT = 48.0;
    public static readonly GAP = 6.0;
    public static readonly NO_BOX = -1;
    private static readonly GOLDEN_ANGLE = 137.508;
    private static readonly SATURATION = 0.65;
    private static readonly LIGHTNESS = 0.75;

    // The boxes, in the order of the levels: the index, whether it is a leaf, its parent and where it is
    private readonly elements: number[] = [];
    private readonly leaves: boolean[] = [];
    private readonly parents: number[] = [];
    private readonly depths: number[] = [];
    private readonly boxOfNode: number[];
    private centers: number[] = [];
    private rightBoxes: number[] = [];
    private leftBoxes: number[] = [];

    public constructor(tree: DoomBspTree) {
        this.boxOfNode = new Array<number>(tree.getNumberOfNodes()).fill(DoomBspTreeLayout.NO_BOX);
        if (tree.getRoot() === DoomBspTree.NO_NODE) {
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
    private addBoxes(tree: DoomBspTree): void {
        const rights: number[] = [];
        const lefts: number[] = [];
        this.add(tree.getRoot(), false, DoomBspTreeLayout.NO_BOX, 0);
        for (let box = 0; box < this.elements.length; box++) {
            rights.push(DoomBspTreeLayout.NO_BOX);
            lefts.push(DoomBspTreeLayout.NO_BOX);
            if (this.leaves[box]) {
                continue;
            }
            const node = tree.getNode(this.elements[box]!);
            for (let side = 1; side >= 0; side--) {
                const child = node.getChild(side);
                const leaf = DoomBspNode.isLeaf(child);
                const index = DoomBspNode.indexOf(child);
                if (!leaf && (index >= tree.getNumberOfNodes() || this.boxOfNode[index] !== DoomBspTreeLayout.NO_BOX)) {
                    continue;
                }
                if (side === 0) {
                    rights[box] = this.elements.length;
                } else {
                    lefts[box] = this.elements.length;
                }
                this.add(index, leaf, box, this.depths[box]! + 1);
            }
        }
        this.rightBoxes = rights;
        this.leftBoxes = lefts;
    }

    private add(index: number, leaf: boolean, parent: number, depth: number): void {
        if (!leaf) {
            this.boxOfNode[index] = this.elements.length;
        }
        this.elements.push(index);
        this.leaves.push(leaf);
        this.parents.push(parent);
        this.depths.push(depth);
    }

    /**
    Lays out the subtree of a box, and gives its contour: for each level from the one of the box, the left end and the
    right end of the subtree, relative to the center of the box
    @param offsets receives the center of each child relative to the center of its parent
    */
    private contourOf(box: number, offsets: number[]): number[][] {
        const half = this.getWidth(box) / 2.0;
        const left = this.leftBoxes[box]!;
        const right = this.rightBoxes[box]!;
        if (left === DoomBspTreeLayout.NO_BOX && right === DoomBspTreeLayout.NO_BOX) {
            return [[-half], [half]];
        }
        if (left === DoomBspTreeLayout.NO_BOX || right === DoomBspTreeLayout.NO_BOX) {
            const only = left === DoomBspTreeLayout.NO_BOX ? right : left;
            offsets[only] = 0.0;
            return DoomBspTreeLayout.withTop(this.contourOf(only, offsets), half);
        }
        const leftContour = this.contourOf(left, offsets);
        const rightContour = this.contourOf(right, offsets);
        let distance = 0.0;
        const common = Math.min(leftContour[0]!.length, rightContour[0]!.length);
        for (let level = 0; level < common; level++) {
            distance = Math.max(distance, leftContour[1]![level]! - rightContour[0]![level]! + DoomBspTreeLayout.GAP);
        }
        offsets[left] = -distance / 2.0;
        offsets[right] = distance / 2.0;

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
        return DoomBspTreeLayout.withTop(merged, half);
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
        return node >= 0 && node < this.boxOfNode.length ? this.boxOfNode[node]! : DoomBspTreeLayout.NO_BOX;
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
        return DoomBspTreeLayout.NO_BOX;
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
        return this.depths[box]! * DoomBspTreeLayout.LEVEL_HEIGHT;
    }

    public getWidth(box: number): number {
        return this.leaves[box] ? DoomBspTreeLayout.LEAF_WIDTH : DoomBspTreeLayout.NODE_WIDTH;
    }

    public getHeight(box: number): number {
        return this.leaves[box] ? DoomBspTreeLayout.LEAF_HEIGHT : DoomBspTreeLayout.NODE_HEIGHT;
    }

    public getColor(box: number): ColorRgb {
        return DoomBspTreeLayout.colorOf(box);
    }

    /**
    The color of the box of the right child (side 0) or of the left child (side 1) of a node, or null when the node
    or its child has no box
    */
    public getChildColor(node: number, side: number): ColorRgb | null {
        const box = this.getBoxOfNode(node);
        if (box === DoomBspTreeLayout.NO_BOX || this.getChildBox(box, side) === DoomBspTreeLayout.NO_BOX) {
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
                Math.abs(x - this.getX(box)) <= DoomBspTreeLayout.NODE_WIDTH / 2.0 &&
                Math.abs(y - this.getY(box)) <= DoomBspTreeLayout.NODE_HEIGHT / 2.0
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
        return DoomBspTreeLayout.NO_BOX;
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
        const self = DoomBspTreeLayout;
        const hue = ((order * self.GOLDEN_ANGLE) % 360.0) / 360.0;
        const q =
            self.LIGHTNESS < 0.5
                ? self.LIGHTNESS * (1.0 + self.SATURATION)
                : self.LIGHTNESS + self.SATURATION - self.LIGHTNESS * self.SATURATION;
        const p = 2.0 * self.LIGHTNESS - q;
        return new ColorRgb(
            self.channel(p, q, hue + 1.0 / 3.0),
            self.channel(p, q, hue),
            self.channel(p, q, hue - 1.0 / 3.0),
        );
    }

    private static channel(p: number, q: number, hue: number): number {
        let t = hue;
        if (t < 0.0) {
            t += 1.0;
        }
        if (t > 1.0) {
            t -= 1.0;
        }
        if (t < 1.0 / 6.0) {
            return p + (q - p) * 6.0 * t;
        }
        if (t < 1.0 / 2.0) {
            return q;
        }
        if (t < 2.0 / 3.0) {
            return p + (q - p) * (2.0 / 3.0 - t) * 6.0;
        }
        return p;
    }
}
