import { describe, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Random } from "java/util/Random.js";
import { AxisAlignedBoundingBox } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { BinarySpacePartitionElement } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.js";
import { BinarySpacePartitionLeafObjects } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafObjects.js";
import { BinarySpacePartitionTree } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.js";
import { InfinitePlane } from "vsdk/toolkit/environment/geometry/surface/InfinitePlane.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { expectEq, expectTrue } from "../../../../GTestAssertions.js";

const BOX = new AxisAlignedBoundingBox(new Vector3Dd(-8, -8, -8), new Vector3Dd(8, 8, 8));

function node(index: number): BinarySpacePartitionElement {
    return BinarySpacePartitionElement.ofNode(index);
}

function leaf(index: number): BinarySpacePartitionElement {
    return BinarySpacePartitionElement.ofLeaf(index);
}

function addBox(boxes: ArrayList<number>, low: Vector3Dd, high: Vector3Dd): void {
    for (let k = 0; k < 6; k++) {
        boxes.add(k < 3 ? low.component(k) : high.component(k - 3));
    }
}

function contains(objects: BinarySpacePartitionLeafObjects, leafIndex: number, object: number): boolean {
    for (let i = 0; i < objects.getCount(leafIndex); i++) {
        if (objects.getObject(leafIndex, i) === object) {
            return true;
        }
    }
    return false;
}

/* In front of x = 0 the leaf 0; behind it, in front of y = 0 the leaf 1, and behind both, the leaf 0 again */
function buildTreeWithASharedLeaf(tree: BinarySpacePartitionTree): void {
    tree.addPlane(new InfinitePlane(1, 0, 0, 0));
    tree.addPlane(new InfinitePlane(0, 1, 0, 0));
    tree.addNode(0, leaf(0), node(1), BOX);
    tree.addNode(1, leaf(1), leaf(0), BOX);
    tree.addLeaf(BOX);
    tree.addLeaf(BOX);
    tree.finish();
}

describe("BinarySpacePartitionLeafObjectsTest", () => {
    it("given_boxesInATree_when_theirLeavesAreFound_then_eachLeafHasTheOnesThatTouchIt", () => {
        // 1. Arrange
        const tree = new BinarySpacePartitionTree();
        buildTreeWithASharedLeaf(tree);
        const boxes = new ArrayList<number>();
        addBox(boxes, new Vector3Dd(1, 1, 1), new Vector3Dd(2, 2, 2));
        addBox(boxes, new Vector3Dd(-2, 1, 1), new Vector3Dd(-1, 2, 2));
        addBox(boxes, new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));

        // 2. Action
        const objects = new BinarySpacePartitionLeafObjects(tree, boxes);

        // 3. Assert: the last one is at the three sides. The leaf 0 has the list of its parent, the node 1
        expectEq(3, objects.getObjectCount());
        expectEq(BinarySpacePartitionLeafObjects.NO_LIST, objects.getList(0, 1));
        expectEq(1, objects.getList(1, 0));
        expectEq(0, objects.getList(1, 1));
        expectEq(1, objects.getCount(0));
        expectEq(2, objects.getObject(0, 0));
        const front = objects.getList(0, 0);
        expectEq(2, front);
        expectEq(2, objects.getCount(front));
        expectEq(0, objects.getObject(front, 0));
        expectEq(2, objects.getObject(front, 1));
        expectEq(2, objects.getCount(1));
        expectEq(1, objects.getObject(1, 0));
        expectEq(2, objects.getObject(1, 1));
    });

    it("given_aBoxThatEndsOnAPlane_when_itsLeavesAreFound_then_itIsAtBothSides", () => {
        const tree = new BinarySpacePartitionTree();
        buildTreeWithASharedLeaf(tree);
        const boxes = new ArrayList<number>();
        addBox(boxes, new Vector3Dd(0, 1, 1), new Vector3Dd(2, 2, 2));
        addBox(boxes, new Vector3Dd(-2, 1, 1), new Vector3Dd(0, 2, 2));

        const objects = new BinarySpacePartitionLeafObjects(tree, boxes);

        expectEq(2, objects.getCount(objects.getList(0, 0)));
        expectEq(2, objects.getCount(1));
        expectEq(0, objects.getCount(0));
    });

    it("given_aNodeWithTheSameLeafAtBothSides_when_itsListsAreAsked_then_theyAreTwo", () => {
        const tree = new BinarySpacePartitionTree();
        tree.addPlane(new InfinitePlane(1, 0, 0, 0));
        tree.addNode(0, leaf(0), leaf(0), BOX);
        tree.addLeaf(BOX);
        tree.finish();
        const boxes = new ArrayList<number>();
        addBox(boxes, new Vector3Dd(-2, 1, 1), new Vector3Dd(-1, 2, 2));

        const objects = new BinarySpacePartitionLeafObjects(tree, boxes);

        expectEq(0, objects.getList(0, 0));
        expectEq(1, objects.getList(0, 1));
        expectEq(0, objects.getCount(0));
        expectEq(1, objects.getCount(1));
    });

    it("given_anEmptyBox_when_theLeavesAreFound_then_itIsInNone", () => {
        const tree = new BinarySpacePartitionTree();
        buildTreeWithASharedLeaf(tree);
        const boxes = new ArrayList<number>();
        const none = AxisAlignedBoundingBox.empty();
        addBox(boxes, none.getMin(), none.getMax());

        const objects = new BinarySpacePartitionLeafObjects(tree, boxes);

        expectEq(1, objects.getObjectCount());
        expectEq(0, objects.getCount(0));
        expectEq(0, objects.getCount(1));
    });

    it("given_aTreeWithoutNodes_when_theLeavesAreFound_then_itsLeafHasAll", () => {
        const tree = new BinarySpacePartitionTree();
        tree.addLeaf(BOX);
        tree.finish();
        const boxes = new ArrayList<number>();
        addBox(boxes, new Vector3Dd(1, 1, 1), new Vector3Dd(2, 2, 2));
        addBox(boxes, new Vector3Dd(20, 1, 1), new Vector3Dd(22, 2, 2));

        const objects = new BinarySpacePartitionLeafObjects(tree, boxes);

        expectEq(2, objects.getCount(0));
    });

    it("given_randomPointsOfBoxes_when_theirLeavesAreFound_then_theyHaveTheBox", () => {
        // 1. Arrange
        const random = new Random(3);
        const place = (): number => 16 * random.nextDouble() - 8;
        const NODES = 31;
        const tree = new BinarySpacePartitionTree();
        for (let i = 0; i < NODES; i++) {
            tree.addPlane(
                new InfinitePlane(new Vector3Dd(place(), place(), place()), new Vector3Dd(place(), place(), place())),
            );
            const child = 2 * i + 1;
            tree.addNode(
                i,
                child < NODES ? node(child) : leaf(child - NODES),
                child < NODES ? node(child + 1) : leaf(child + 1 - NODES),
                BOX,
            );
        }
        for (let i = 0; i <= NODES; i++) {
            tree.addLeaf(BOX);
        }
        tree.finish();
        const boxes = new ArrayList<number>();
        const COUNT = 100;
        for (let i = 0; i < COUNT; i++) {
            const low = new Vector3Dd(place(), place(), place());
            addBox(boxes, low, low.add(new Vector3Dd(random.nextDouble(), random.nextDouble(), random.nextDouble())));
        }

        // 2. Action
        const objects = new BinarySpacePartitionLeafObjects(tree, boxes);

        // 3. Assert
        for (let i = 0; i < COUNT; i++) {
            for (let k = 0; k < 50; k++) {
                let point = new Vector3Dd();
                for (let axis = 0; axis < 3; axis++) {
                    const low = boxes.get(6 * i + axis);
                    point = point.withComponent(axis, low + (boxes.get(6 * i + 3 + axis) - low) * random.nextDouble());
                }
                expectTrue(contains(objects, tree.findLeaf(point), i));
            }
        }
    });
});
