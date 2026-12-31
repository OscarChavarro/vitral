// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTreeTest.cpp
import { describe, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import { Random } from "java/util/Random.js";
import { AxisAlignedBoundingBox } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { BinarySpacePartitionElement } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.js";
import { BinarySpacePartitionTree } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.js";
import { InfinitePlane } from "vsdk/toolkit/environment/geometry/surface/InfinitePlane.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { expectEq, expectThrow, expectTrue } from "../../../../GTestAssertions.js";

function box(x0: number, y0: number, x1: number, y1: number): AxisAlignedBoundingBox {
    return new AxisAlignedBoundingBox(new Vector3Dd(x0, y0, 0), new Vector3Dd(x1, y1, 1));
}

function node(index: number): BinarySpacePartitionElement {
    return BinarySpacePartitionElement.ofNode(index);
}

function leaf(index: number): BinarySpacePartitionElement {
    return BinarySpacePartitionElement.ofLeaf(index);
}

function coordinate(random: Random): number {
    return 4 * random.nextDouble() - 2;
}

/*
The square [-1, 1] x [-1, 1]: x = 0 splits it, y = 0 splits the front, and the
diagonal x + y = -0.5 the back. The leaf 0 is shared by both branches. The
node 3 is the root of a second tree, over the same planes.
*/
function buildTree(tree: BinarySpacePartitionTree): void {
    tree.addPlane(new InfinitePlane(1, 0, 0, 0));
    tree.addPlane(new InfinitePlane(0, 1, 0, 0));
    tree.addPlane(new InfinitePlane(1, 1, 0, 0.5));
    tree.addNode(0, node(1), node(2), box(-1, -1, 1, 1));
    tree.addNode(1, leaf(1), leaf(0), box(0, -1, 1, 1));
    tree.addNode(2, leaf(2), leaf(0), box(-1, -1, 0, 1));
    tree.addNode(1, leaf(3), leaf(4), box(-1, -1, 1, 1));
    for (let i = 0; i < 5; i++) {
        tree.addLeaf(box(-i, -1, i, 1));
    }
    tree.finish();
}

describe("BinarySpacePartitionTreeTest", () => {
    it("given_randomPoints_when_theirLeafIsSearched_then_itIsTheOneThatHasThem", () => {
        const tree = new BinarySpacePartitionTree();
        buildTree(tree);
        const random = new Random(1);
        for (let i = 0; i < 2000; i++) {
            // 1. Arrange
            const x = 2 * random.nextDouble() - 1;
            const y = 2 * random.nextDouble() - 1;
            const expected = x > 0 ? (y > 0 ? 1 : 0) : x + y > -0.5 ? 2 : 0;

            // 2. Action and assert
            expectEq(expected, tree.findLeaf(new Vector3Dd(x, y, 0.5)));
            expectEq(y > 0 ? 3 : 4, tree.findLeaf(new Vector3Dd(x, y, 0.5), node(3)));
        }
    });

    it("given_aPointOnAPlane_when_itsLeafIsSearched_then_itIsBehindThePlane", () => {
        const tree = new BinarySpacePartitionTree();
        buildTree(tree);
        expectEq(2, tree.findLeaf(new Vector3Dd(0, 0.5, 0)));
        expectEq(0, tree.findLeaf(new Vector3Dd(0.5, 0, 0)));
        expectEq(0, tree.findLeaf(new Vector3Dd(-0.25, -0.25, 0)));
    });

    it("given_randomBoxes_when_theirSidesAreAsked_then_theyAreThoseOfTheirCorners", () => {
        const random = new Random(3);
        for (let i = 0; i < 5000; i++) {
            // 1. Arrange
            const axis = i % 4; // The last one is an oblique plane
            const plane =
                axis === 3
                    ? new InfinitePlane(coordinate(random), coordinate(random), coordinate(random), coordinate(random))
                    : new InfinitePlane(axis === 0 ? 1 : 0, axis === 1 ? 1 : 0, axis === 2 ? 1 : 0, coordinate(random));
            const tree = new BinarySpacePartitionTree();
            tree.addPlane(plane);
            tree.addNode(0, leaf(0), leaf(0), box(0, 0, 1, 1));
            tree.addLeaf(box(0, 0, 1, 1));
            tree.finish();
            const minimum = new Vector3Dd(coordinate(random), coordinate(random), coordinate(random));
            const given = new AxisAlignedBoundingBox(
                minimum,
                minimum.add(new Vector3Dd(random.nextDouble(), random.nextDouble(), random.nextDouble())),
            );

            // 2. Action
            const sides = tree.getSidesOfBox(tree.getRoot(), given);

            // 3. Assert
            const corners: Vector3Dd[] = [];
            given.corners(corners);
            let expected = 0;
            for (let corner = 0; corner < 8; corner++) {
                expected |=
                    plane.pointDistance(corners[corner]!) > 0
                        ? BinarySpacePartitionTree.FRONT
                        : BinarySpacePartitionTree.BACK;
            }
            expectEq(expected, sides);
        }
    });

    it("given_boxesThatTouchAPlane_when_theirSidesAreAsked_then_theyAreWhereTheBoxIs", () => {
        const tree = new BinarySpacePartitionTree();
        buildTree(tree);
        expectEq(BinarySpacePartitionTree.FRONT, tree.getSidesOfBox(node(0), box(0, 0, 1, 1)));
        expectEq(BinarySpacePartitionTree.BACK, tree.getSidesOfBox(node(0), box(-1, 0, 0, 1)));
        expectEq(BinarySpacePartitionTree.FRONT, tree.getSidesOfBox(node(2), box(-0.25, -0.25, 1, 1)));
        expectEq(BinarySpacePartitionTree.BACK, tree.getSidesOfBox(node(2), box(-1, -1, -0.25, -0.25)));
    });

    it("given_aTree_when_itsElementsAreAsked_then_theirPartsAreKnown", () => {
        const tree = new BinarySpacePartitionTree();
        buildTree(tree);
        expectTrue(tree.getRoot().equals(node(0)));
        expectTrue(tree.getChild(node(0), 1).equals(node(2)));
        expectTrue(tree.getParent(node(0)).isNone());
        expectTrue(tree.getParent(node(3)).isNone());
        expectTrue(tree.getParent(node(2)).equals(node(0)));
        expectTrue(tree.getParent(leaf(1)).equals(node(1)));
        expectTrue(tree.getParent(leaf(0)).equals(node(2))); // shared: the last one
        expectEq(tree.getPlane(1), tree.getPlaneOf(node(3)));
        expectEq(1, tree.getPlaneIndexOf(node(3)));
        expectEq(3.0, tree.getBounds(leaf(3)).getMax().x());
        expectEq(0.0, tree.getBounds(node(1)).getMin().x());
    });

    it("given_noNodes_when_aLeafIsSearched_then_itIsTheOnlyOne", () => {
        const tree = new BinarySpacePartitionTree();
        tree.addLeaf(box(0, 0, 1, 1));
        tree.finish();
        expectEq(0, tree.findLeaf(new Vector3Dd(5, 5, 5)));
    });

    it("given_wrongIndices_when_aTreeIsFinished_then_itIsRejected", () => {
        const planeIndices = [1, -1, 0, 0, 0, 0];
        const children: [BinarySpacePartitionElement, BinarySpacePartitionElement][] = [
            [leaf(0), leaf(0)],
            [leaf(0), leaf(0)],
            [leaf(1), leaf(0)],
            [leaf(0), node(2)],
            [leaf(0), new BinarySpacePartitionElement()],
            [node(1), node(1)],
        ];
        for (let i = 0; i < 6; i++) {
            const tree = new BinarySpacePartitionTree();
            tree.addPlane(new InfinitePlane(1, 0, 0, 0));
            tree.addNode(planeIndices[i]!, children[i]![0], children[i]![1], box(0, 0, 1, 1));
            tree.addNode(0, leaf(0), leaf(0), box(0, 0, 1, 1));
            tree.addLeaf(box(0, 0, 1, 1));
            expectThrow(IllegalArgumentException, () => tree.finish(), String(i));
        }
        expectThrow(IllegalArgumentException, () => new BinarySpacePartitionTree().finish());
    });

    it("given_nodesInACycle_when_aTreeIsFinished_then_itIsRejected", () => {
        // The children in front of the nodes 0, 1 and 2; behind them there is a leaf
        const fronts = [
            [node(0), leaf(0), leaf(0)], // The node 0 is below itself
            [leaf(0), node(0), leaf(0)], // The node 0 is not a root
            [leaf(0), node(2), node(1)], // A cycle out of the first tree
        ];
        for (let i = 0; i < 3; i++) {
            const tree = new BinarySpacePartitionTree();
            tree.addPlane(new InfinitePlane(1, 0, 0, 0));
            tree.addLeaf(box(0, 0, 1, 1));
            for (let j = 0; j < 3; j++) {
                tree.addNode(0, fronts[i]![j]!, leaf(0), box(0, 0, 1, 1));
            }
            expectThrow(IllegalArgumentException, () => tree.finish(), String(i));
        }
    });

    it("given_planesThatAreNotNormalized_when_theyAreAsked_then_theyAreAsTheyWereGiven", () => {
        const tree = new BinarySpacePartitionTree();
        expectEq(0, tree.addPlane(new InfinitePlane(0, 3, 4, -10)));
        expectEq(1, tree.addPlane(new InfinitePlane(0, 0, -2, 1)));
        expectEq(2, tree.getPlaneCount());
        expectTrue(
            tree
                .getPlane(0)
                .getCoefficients()
                .equals(new Vector3Dd(0, 3, 4)),
        );
        expectEq(-10.0, tree.getPlane(0).getConstantCoefficient());
        expectEq(15.0, tree.getPlane(0).pointDistance(new Vector3Dd(7, 3, 4)));
        expectEq(3.0, tree.getPlane(0).signedDistance(new Vector3Dd(7, 3, 4)));
    });

    // The tree keeps a copy, not a reference to the plane of the caller
    it("given_aPlaneOfTheTree_when_theCallerChangesItsOwn_then_theTreeDoesNotChange", () => {
        const plane = new InfinitePlane(1, 0, 0, 0);
        const tree = new BinarySpacePartitionTree();
        tree.addPlane(plane);
        plane.setCoefficients(new Vector3Dd(0, 3, 4), -10);
        expectTrue(
            tree
                .getPlane(0)
                .getCoefficients()
                .equals(new Vector3Dd(1, 0, 0)),
        );
        expectEq(0.0, tree.getPlane(0).getConstantCoefficient());
    });

    it("given_aFinishedTree_when_somethingIsAdded_then_itIsRejected", () => {
        const tree = new BinarySpacePartitionTree();
        buildTree(tree);
        expectThrow(IllegalStateException, () => tree.addPlane(new InfinitePlane(1, 0, 0, 0)));
        expectThrow(IllegalStateException, () => tree.addNode(0, leaf(0), leaf(0), box(0, 0, 1, 1)));
        expectThrow(IllegalStateException, () => tree.addLeaf(box(0, 0, 1, 1)));
        expectThrow(IllegalStateException, () => tree.finish());
    });
});
