// Port of java/base/src/test/vsdk/toolkit/render/BinaryTreeLayoutTest.java
import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Bounds2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { DoomBspNode } from "vsdk/toolkit/environment/geometry/doom/DoomBspNode.js";
import { DoomBspTree } from "vsdk/toolkit/environment/geometry/doom/DoomBspTree.js";
import { BinaryTreeLayout } from "vsdk/toolkit/render/BinaryTreeLayout.js";
import { DoomBspTreeSource } from "vsdk/toolkit/render/doom/DoomBspTreeSource.js";

// Trees written as the node builders do, the root last.

function node(rightChild: number, leftChild: number): DoomBspNode {
    return new DoomBspNode(
        new Vector2Di(0, 0),
        new Vector2Di(0, 64),
        new Bounds2Di(),
        new Bounds2Di(),
        rightChild,
        leftChild,
    );
}

function leaf(index: number): number {
    return index | DoomBspNode.LEAF_FLAG;
}

/** Node 2 has node 0 at its right and node 1 at its left; nodes 0 and 1 have the leaves 0 to 3 */
function balanced(): DoomBspTree {
    const nodes = new ArrayList<DoomBspNode>();
    nodes.add(node(leaf(0), leaf(1)));
    nodes.add(node(leaf(2), leaf(3)));
    nodes.add(node(0, 1));
    return new DoomBspTree(nodes);
}

/** A chain to the left: node 2 has the leaf 0 at its right and node 1 at its left, and so on */
function chain(): DoomBspTree {
    const nodes = new ArrayList<DoomBspNode>();
    nodes.add(node(leaf(2), leaf(3)));
    nodes.add(node(leaf(1), 0));
    nodes.add(node(leaf(0), 1));
    return new DoomBspTree(nodes);
}

describe("BinaryTreeLayoutTest", () => {
    it("boxesGoInTheOrderOfTheLevelsFromTheRoot", () => {
        // Action
        const layout = new BinaryTreeLayout(new DoomBspTreeSource(balanced()));

        // Assert: the root, its left and its right child, then the four leaves
        expect(layout.getNumberOfBoxes()).toBe(7);
        expect(layout.getElement(0)).toBe(2);
        expect(layout.getElement(1)).toBe(1);
        expect(layout.getElement(2)).toBe(0);
        expect(layout.isLeaf(3)).toBe(true);
        expect(layout.getBoxOfNode(2)).toBe(0);
        expect(layout.getChildBox(0, 0)).toBe(2);
        expect(layout.getChildBox(0, 1)).toBe(1);
        expect(layout.getParent(5)).toBe(2);
        expect(layout.getDepth(6)).toBe(2);
        expect(layout.getY(6)).toBeCloseTo(2 * BinaryTreeLayout.LEVEL_HEIGHT, 9);
    });

    it("theLeavesArePackedWithTheGap", () => {
        // Action
        const layout = new BinaryTreeLayout(new DoomBspTreeSource(balanced()));

        // Assert: the root at the origin, symmetric, and the four leaves side by side with GAP between them
        const leafStep = BinaryTreeLayout.LEAF_WIDTH + BinaryTreeLayout.GAP;
        expect(layout.getX(0)).toBeCloseTo(0.0, 9);
        expect(layout.getX(1)).toBeCloseTo(-leafStep, 9);
        expect(layout.getX(2)).toBeCloseTo(leafStep, 9);
        for (let box = 3; box < 6; box++) {
            expect(layout.getX(box + 1) - layout.getX(box)).toBeCloseTo(leafStep, 9);
        }
        const bounds = layout.calculateBounds();
        expect(bounds[0]).toBeCloseTo(-1.5 * leafStep - BinaryTreeLayout.LEAF_WIDTH / 2.0, 9);
        expect(bounds[2]).toBeCloseTo(-bounds[0]!, 9);
    });

    it("aLeafNearTheRootDoesNotWidenTheLevelsBelowIt", () => {
        // Action
        const layout = new BinaryTreeLayout(new DoomBspTreeSource(chain()));

        // Assert: the leaf 0 at the right of the root is nearer to the subtree of the left than a whole column away
        const leafOfTheRoot = layout.getChildBox(0, 0);
        const nodeOfTheLeft = layout.getChildBox(0, 1);
        expect(layout.isLeaf(leafOfTheRoot)).toBe(true);
        expect(layout.getX(leafOfTheRoot) - layout.getX(nodeOfTheLeft)).toBeCloseTo(
            (BinaryTreeLayout.NODE_WIDTH + BinaryTreeLayout.LEAF_WIDTH) / 2.0 + BinaryTreeLayout.GAP,
            9,
        );
    });

    it("childrenHaveColorsOfTheirOwn", () => {
        // Action
        const layout = new BinaryTreeLayout(new DoomBspTreeSource(balanced()));

        // Assert
        const right = layout.getChildColor(2, 0)!;
        const left = layout.getChildColor(2, 1)!;
        expect(right.getR()).toBeCloseTo(layout.getColor(2).getR(), 9);
        expect(ColorRgb.distance(right, left)).toBeGreaterThan(0.1);
        expect(layout.getChildColor(7, 0)).toBeNull();
        // The first color is a pastel red
        expect(BinaryTreeLayout.colorOf(0).getR()).toBeGreaterThan(BinaryTreeLayout.colorOf(0).getG());
    });

    it("picksTheNodeUnderAPoint", () => {
        // Arrange
        const layout = new BinaryTreeLayout(new DoomBspTreeSource(balanced()));

        // Assert
        expect(layout.pickNode(0.0, 0.0)).toBe(2);
        expect(layout.pickNode(layout.getX(2) + 5.0, layout.getY(2) - 5.0)).toBe(0);
        expect(layout.pickNode(layout.getX(3), layout.getY(3))).toBe(-1);
        expect(layout.pickNode(1000.0, 0.0)).toBe(-1);
    });

    it("boxesOfNodesAndOfLeavesArePicked", () => {
        // Action
        const layout = new BinaryTreeLayout(new DoomBspTreeSource(balanced()));
        const leaf = layout.getElement(3);

        // Assert
        expect(layout.isLeaf(3)).toBe(true);
        expect(layout.pickBox(0.0, 0.0)).toBe(0);
        expect(layout.pickBox(layout.getX(3), layout.getY(3))).toBe(3);
        expect(layout.pickBox(1000.0, 0.0)).toBe(BinaryTreeLayout.NO_BOX);
        expect(layout.getBoxOfLeaf(leaf)).toBe(3);
        expect(layout.getBoxOfLeaf(99)).toBe(BinaryTreeLayout.NO_BOX);
    });

    it("aTreeWithoutRootHasNoBoxes", () => {
        // Action
        const layout = new BinaryTreeLayout(new DoomBspTreeSource(new DoomBspTree(new ArrayList<DoomBspNode>())));

        // Assert
        expect(layout.getNumberOfBoxes()).toBe(0);
        expect(layout.getBoxOfNode(0)).toBe(BinaryTreeLayout.NO_BOX);
    });
});
