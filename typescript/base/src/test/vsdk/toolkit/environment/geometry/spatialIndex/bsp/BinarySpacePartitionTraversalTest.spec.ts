// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTraversalTest.cpp
import { describe, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Random } from "java/util/Random.js";
import { AxisAlignedBoundingBox } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { BinarySpacePartitionElement } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.js";
import { BinarySpacePartitionLeafSet } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafSet.js";
import { BinarySpacePartitionTree } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.js";
import { InfinitePlane } from "vsdk/toolkit/environment/geometry/surface/InfinitePlane.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { expectEq, expectGt, expectTrue } from "../../../../GTestAssertions.js";

/*
The walks that the programs do over a partition: the cell of a leaf, the order
from the eye, the leaves of a box and the copy of the tables. They use the
public interface alone, over a tree of random planes. All the numbers are small
integers: each test is exact, and many points are on a plane.
*/

const LEVELS = 7;
const NODE_COUNT = (1 << LEVELS) - 1;
const LEAF_COUNT = 1 << LEVELS;

function integer(random: Random, limit: number): number {
    return random.nextInt(2 * limit + 1) - limit;
}

function latticePoint(random: Random): Vector3Dd {
    const x = integer(random, 8);
    const y = integer(random, 8);
    const z = integer(random, 8);
    return new Vector3Dd(x, y, z);
}

function childOf(nodeIndex: number, side: number): BinarySpacePartitionElement {
    const child = 2 * nodeIndex + 1 + side;
    return child < NODE_COUNT
        ? BinarySpacePartitionElement.ofNode(child)
        : BinarySpacePartitionElement.ofLeaf(child - NODE_COUNT);
}

/* All the branches have `LEVELS` nodes: the children of the node i are 2i + 1 and 2i + 2 */
function buildRandomTree(tree: BinarySpacePartitionTree, random: Random): void {
    const bounds = new AxisAlignedBoundingBox(new Vector3Dd(-8, -8, -8), new Vector3Dd(8, 8, 8));
    for (let i = 0; i < NODE_COUNT; i++) {
        let normal = new Vector3Dd(0, 0, 0);
        while (normal.equals(new Vector3Dd(0, 0, 0))) {
            normal = new Vector3Dd(integer(random, 2), integer(random, 2), integer(random, 2));
        }
        const point = latticePoint(random);
        tree.addPlane(new InfinitePlane(normal.x(), normal.y(), normal.z(), -normal.dotProduct(point)));
        tree.addNode(i, childOf(i, 0), childOf(i, 1), bounds);
    }
    for (let i = 0; i < LEAF_COUNT; i++) {
        tree.addLeaf(bounds);
    }
    tree.finish();
}

/* If a point is on the side of the leaf of all the planes of its branch */
function isInCell(tree: BinarySpacePartitionTree, leaf: number, point: Vector3Dd): boolean {
    let child = BinarySpacePartitionElement.ofLeaf(leaf);
    for (let node = tree.getParent(child); !node.isNone(); node = tree.getParent(node)) {
        const leafIsInFront = tree.getChild(node, 0).equals(child);
        if (tree.getPlaneOf(node).pointDistance(point) > 0 !== leafIsInFront) {
            return false;
        }
        child = node;
    }
    return true;
}

function visitFromFrontToBack(
    tree: BinarySpacePartitionTree,
    element: BinarySpacePartitionElement,
    eye: Vector3Dd,
    order: ArrayList<number>,
): void {
    if (element.isLeaf()) {
        order.add(element.getIndex());
        return;
    }
    const side = tree.getPlaneOf(element).pointDistance(eye) > 0 ? 0 : 1;
    visitFromFrontToBack(tree, tree.getChild(element, side), eye, order);
    visitFromFrontToBack(tree, tree.getChild(element, 1 - side), eye, order);
}

function addLeavesOfBox(
    tree: BinarySpacePartitionTree,
    element: BinarySpacePartitionElement,
    box: AxisAlignedBoundingBox,
    leaves: BinarySpacePartitionLeafSet,
): void {
    if (element.isLeaf()) {
        leaves.add(element.getIndex());
        return;
    }
    const sides = tree.getSidesOfBox(element, box);
    if ((sides & BinarySpacePartitionTree.FRONT) !== 0) {
        addLeavesOfBox(tree, tree.getChild(element, 0), box, leaves);
    }
    if ((sides & BinarySpacePartitionTree.BACK) !== 0) {
        addLeavesOfBox(tree, tree.getChild(element, 1), box, leaves);
    }
}

describe("BinarySpacePartitionTraversalTest", () => {
    it("given_randomPoints_when_theCellsAreMadeFromTheirBranches_then_eachPointIsInOne", () => {
        // 1. Arrange
        const random = new Random(11);
        const tree = new BinarySpacePartitionTree();
        buildRandomTree(tree, random);
        let pointsOnAPlane = 0;

        for (let i = 0; i < 2000; i++) {
            const point = latticePoint(random);

            // 2. Action
            const leaf = tree.findLeaf(point);

            // 3. Assert
            let wrongCells = 0; // One assertion for each point: one for each cell takes seconds
            for (let j = 0; j < LEAF_COUNT; j++) {
                wrongCells += isInCell(tree, j, point) === (j === leaf) ? 0 : 1;
            }
            expectEq(0, wrongCells);
            for (let j = 0; j < NODE_COUNT; j++) {
                pointsOnAPlane += tree.getPlane(j).pointDistance(point) === 0 ? 1 : 0;
            }
        }
        expectGt(pointsOnAPlane, 1000);
    });

    it("given_anEye_when_theSideOfTheEyeGoesFirst_then_aRayMeetsTheLeavesInThatOrder", () => {
        const random = new Random(12);
        const tree = new BinarySpacePartitionTree();
        buildRandomTree(tree, random);
        for (let i = 0; i < 50; i++) {
            // 1. Arrange
            const eye = latticePoint(random);

            // 2. Action
            const order = new ArrayList<number>();
            visitFromFrontToBack(tree, tree.getRoot(), eye, order);

            // 3. Assert
            expectEq(LEAF_COUNT, order.size());
            const places = new Array<number>(LEAF_COUNT).fill(-1);
            for (let j = 0; j < LEAF_COUNT; j++) {
                expectEq(-1, places[order.get(j)]);
                places[order.get(j)] = j;
            }
            expectEq(0, places[tree.findLeaf(eye)]);
            for (let j = 0; j < 20; j++) {
                const step = latticePoint(random);
                let last = 0;
                let stepsBack = 0;
                // Sixty-fourths are exact
                for (let k = 0; k <= 64; k++) {
                    const place = places[tree.findLeaf(eye.add(step.multiply(k / 64.0)))]!;
                    stepsBack += place < last ? 1 : 0;
                    last = place;
                }
                expectEq(0, stepsBack);
            }
        }
    });

    it("given_randomBoxes_when_theirLeavesAreCollected_then_theyHaveTheInsideOfTheBox", () => {
        const random = new Random(13);
        const tree = new BinarySpacePartitionTree();
        buildRandomTree(tree, random);
        let discarded = 0;
        for (let i = 0; i < 300; i++) {
            // 1. Arrange
            const minimum = latticePoint(random);
            const size = new Vector3Dd(1 + random.nextInt(4), 1 + random.nextInt(4), 1 + random.nextInt(4));

            // 2. Action
            const leaves = new BinarySpacePartitionLeafSet(tree.getLeafCount());
            addLeavesOfBox(tree, tree.getRoot(), new AxisAlignedBoundingBox(minimum, minimum.add(size)), leaves);

            // 3. Assert: the points inside. One on a face can belong to a leaf that the box only touches
            for (let j = 0; j < 50; j++) {
                const inside = minimum.add(
                    new Vector3Dd(
                        (size.x() * (1 + random.nextInt(63))) / 64,
                        (size.y() * (1 + random.nextInt(63))) / 64,
                        (size.z() * (1 + random.nextInt(63))) / 64,
                    ),
                );
                expectTrue(leaves.contains(tree.findLeaf(inside)));
            }
            for (let j = 0; j < LEAF_COUNT; j++) {
                discarded += leaves.contains(j) ? 0 : 1;
            }
        }
        expectGt(discarded, (300 * LEAF_COUNT) / 2);
    });

    it("given_theTablesOfATree_when_anotherOneIsMadeFromThem_then_itIsTheSame", () => {
        // 1. Arrange
        const random = new Random(14);
        const tree = new BinarySpacePartitionTree();
        buildRandomTree(tree, random);

        // 2. Action
        const copy = new BinarySpacePartitionTree();
        for (let i = 0; i < tree.getPlaneCount(); i++) {
            copy.addPlane(tree.getPlane(i));
        }
        for (let i = 0; i < tree.getNodeCount(); i++) {
            const node = BinarySpacePartitionElement.ofNode(i);
            copy.addNode(
                tree.getPlaneIndexOf(node),
                tree.getChild(node, 0),
                tree.getChild(node, 1),
                tree.getBounds(node),
            );
        }
        for (let i = 0; i < tree.getLeafCount(); i++) {
            copy.addLeaf(tree.getBounds(BinarySpacePartitionElement.ofLeaf(i)));
        }
        copy.finish();

        // 3. Assert
        for (let i = 0; i < 2000; i++) {
            const point = latticePoint(random);
            expectEq(tree.findLeaf(point), copy.findLeaf(point));
        }
    });
});
