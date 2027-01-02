// Port of java/base/src/test/vsdk/toolkit/render/BinaryTreeSourceTest.java
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { AxisAlignedBoundingBox } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { BinarySpacePartitionElement } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.js";
import { BinarySpacePartitionTree } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.js";
import { InfinitePlane } from "vsdk/toolkit/environment/geometry/surface/InfinitePlane.js";
import { BinarySpacePartitionTreeSource } from "vsdk/toolkit/render/BinarySpacePartitionTreeSource.js";
import { BinaryTreeLayout } from "vsdk/toolkit/render/BinaryTreeLayout.js";
import type { BinaryTreeSource } from "vsdk/toolkit/render/BinaryTreeSource.js";

const BOX = new AxisAlignedBoundingBox(new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));

/** The node 0 has the leaf 1 in front and the node 1 behind, whose two children are the leaf 0 */
function partition(): BinarySpacePartitionTree {
    const tree = new BinarySpacePartitionTree();
    tree.addPlane(new InfinitePlane(new Vector3Dd(1, 0, 0), new Vector3Dd(0, 0, 0)));
    tree.addLeaf(BOX);
    tree.addLeaf(BOX);
    tree.addNode(0, BinarySpacePartitionElement.ofLeaf(1), BinarySpacePartitionElement.ofNode(1), BOX);
    tree.addNode(0, BinarySpacePartitionElement.ofLeaf(0), BinarySpacePartitionElement.ofLeaf(0), BOX);
    tree.finish();
    return tree;
}

describe("BinaryTreeSourceTest", () => {
    it("given_aPartition_when_laidOut_then_theFrontIsAtTheRight", () => {
        const layout = new BinaryTreeLayout(new BinarySpacePartitionTreeSource(partition()));

        const front = layout.getChildBox(0, 0);
        const back = layout.getChildBox(0, 1);
        expect(layout.isLeaf(front)).toBe(true);
        expect(layout.getElement(front)).toBe(1);
        expect(layout.getBoxOfNode(1)).toBe(back);
        expect(layout.getX(front)).toBeGreaterThan(layout.getX(back));
    });

    it("given_aSharedLeaf_when_laidOut_then_itHasABoxUnderEachNode", () => {
        const layout = new BinaryTreeLayout(new BinarySpacePartitionTreeSource(partition()));

        expect(layout.getNumberOfBoxes()).toBe(5);
        expect(layout.getElement(3)).toBe(0);
        expect(layout.getElement(4)).toBe(0);
        expect(layout.getBoxOfLeaf(0)).toBe(3);
    });

    it("given_aBranch_when_laidOut_then_itsTopIsTheRoot", () => {
        const layout = new BinaryTreeLayout(
            new BinarySpacePartitionTreeSource(partition(), BinarySpacePartitionElement.ofNode(1)),
        );

        expect(layout.getNumberOfBoxes()).toBe(3);
        expect(layout.getElement(0)).toBe(1);
        expect(layout.getBoxOfNode(0)).toBe(BinaryTreeLayout.NO_BOX);
    });

    it("given_aPartitionOfOneLeaf_when_laidOut_then_itIsOneBox", () => {
        const tree = new BinarySpacePartitionTree();
        tree.addLeaf(BOX);
        tree.finish();

        const layout = new BinaryTreeLayout(new BinarySpacePartitionTreeSource(tree));

        expect(layout.getNumberOfBoxes()).toBe(1);
        expect(layout.isLeaf(0)).toBe(true);
    });

    it("given_aDamagedTree_when_laidOut_then_whatDoesNotExistIsLeftOut", () => {
        // The node 0 has itself and a node that does not exist; the node 1, no element
        const damaged: BinaryTreeSource = {
            getNodeCount: () => 2,
            getRoot: () => BinarySpacePartitionElement.ofNode(1),
            getChild: (node, side) => {
                if (node === 1) {
                    return side === 0 ? BinarySpacePartitionElement.ofNode(0) : new BinarySpacePartitionElement();
                }
                return BinarySpacePartitionElement.ofNode(side === 0 ? 0 : 7);
            },
        };

        const layout = new BinaryTreeLayout(damaged);

        expect(layout.getNumberOfBoxes()).toBe(2);
        expect(layout.getChildBox(1, 0)).toBe(BinaryTreeLayout.NO_BOX);
        expect(layout.getChildBox(1, 1)).toBe(BinaryTreeLayout.NO_BOX);
    });
});
