import { describe, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Random } from "java/util/Random.js";
import { AxisAlignedBoundingBox } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { BinarySpacePartitionCell } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionCell.js";
import { BinarySpacePartitionElement } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.js";
import { BinarySpacePartitionTree } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.js";
import { InfinitePlane } from "vsdk/toolkit/environment/geometry/surface/InfinitePlane.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import {
    expectEq,
    expectFalse,
    expectGt,
    expectLe,
    expectNear,
    expectThrow,
    expectTrue,
} from "../../../../GTestAssertions.js";

const TOLERANCE = 1e-6;

const BOX = new AxisAlignedBoundingBox(new Vector3Dd(-8, -8, -8), new Vector3Dd(8, 8, 8));

function node(index: number): BinarySpacePartitionElement {
    return BinarySpacePartitionElement.ofNode(index);
}

function leaf(index: number): BinarySpacePartitionElement {
    return BinarySpacePartitionElement.ofLeaf(index);
}

/* A tree with one plane, and a leaf at each side */
function buildTreeOfPlane(tree: BinarySpacePartitionTree, plane: InfinitePlane): void {
    tree.addPlane(plane);
    tree.addNode(0, leaf(0), leaf(1), BOX);
    tree.addLeaf(BOX);
    tree.addLeaf(BOX);
    tree.finish();
}

function cutBox(plane: InfinitePlane, side: number): BinarySpacePartitionCell {
    const tree = new BinarySpacePartitionTree();
    buildTreeOfPlane(tree, plane);
    return BinarySpacePartitionCell.ofElement(tree, leaf(side), TOLERANCE);
}

function centerOfCorners(corners: ArrayList<Vector3Dd>): Vector3Dd {
    let sum = new Vector3Dd();
    for (let i = 0; i < corners.size(); i++) {
        sum = sum.add(corners.get(i));
    }
    return sum.multiply(1.0 / corners.size());
}

/* A point inside, between the middles of the walls */
function centerOf(cell: BinarySpacePartitionCell): Vector3Dd {
    const middles = new ArrayList<Vector3Dd>();
    for (let i = 0; i < cell.getWallCount(); i++) {
        middles.add(centerOfCorners(cell.getWallPolygon(i)));
    }
    return centerOfCorners(middles);
}

/* If the corners of each wall are on its plane, counterclockwise from out of the cell, and all the others are inside */
function expectConvex(cell: BinarySpacePartitionCell, tolerance: number): void {
    for (let i = 0; i < cell.getWallCount(); i++) {
        const polygon = cell.getWallPolygon(i);
        const normal = cell.getWallNormal(i);
        const middle = centerOfCorners(polygon);
        expectNear(1, normal.length(), 1e-12);
        for (let k = 0; k < polygon.size(); k++) {
            const corner = polygon.get(k).subtract(middle);
            const next = polygon.get((k + 1) % polygon.size()).subtract(middle);
            expectNear(0, corner.dotProduct(normal), tolerance);
            expectGt(corner.crossProduct(next).dotProduct(normal), 0);
        }
        let farthest = -Number.MAX_VALUE;
        for (let other = 0; other < cell.getWallCount(); other++) {
            const corners = cell.getWallPolygon(other);
            for (let k = 0; k < corners.size(); k++) {
                farthest = Math.max(farthest, corners.get(k).subtract(middle).dotProduct(normal));
            }
        }
        expectLe(farthest, tolerance);
    }
}

/* The number of corners of a cell, without the ones that several walls repeat */
function cornerCountOf(cell: BinarySpacePartitionCell, tolerance: number): number {
    const corners = new ArrayList<Vector3Dd>();
    for (let i = 0; i < cell.getWallCount(); i++) {
        const polygon = cell.getWallPolygon(i);
        for (let k = 0; k < polygon.size(); k++) {
            let isNew = true;
            for (let j = 0; j < corners.size() && isNew; j++) {
                isNew = corners.get(j).distance(polygon.get(k)) > tolerance;
            }
            if (isNew) {
                corners.add(polygon.get(k));
            }
        }
    }
    return corners.size();
}

function sideCountOf(cell: BinarySpacePartitionCell): number {
    let count = 0;
    for (let i = 0; i < cell.getWallCount(); i++) {
        count += cell.getWallPolygon(i).size();
    }
    return count;
}

const LEVELS = 6;
const NODE_COUNT = (1 << LEVELS) - 1;

function coordinate(random: Random): number {
    return 16 * random.nextDouble() - 8;
}

function randomPoint(random: Random): Vector3Dd {
    return new Vector3Dd(coordinate(random), coordinate(random), coordinate(random));
}

/* All the branches have `LEVELS` nodes, with planes across the box, multiplied by `scale` */
function buildRandomTree(tree: BinarySpacePartitionTree, random: Random, scale: number): void {
    const box = new AxisAlignedBoundingBox(BOX.getMin().multiply(scale), BOX.getMax().multiply(scale));
    for (let i = 0; i < NODE_COUNT; i++) {
        // One of each two is across an axis, as in the maps of a game
        const axis = random.nextInt(6);
        const normal = axis < 3 ? new Vector3Dd().withComponent(axis, 1) : randomPoint(random);
        const point = randomPoint(random).multiply(scale);
        tree.addPlane(new InfinitePlane(normal, point));
        const children: BinarySpacePartitionElement[] = [];
        for (let side = 0; side < 2; side++) {
            const child = 2 * i + 1 + side;
            children[side] = child < NODE_COUNT ? node(child) : leaf(child - NODE_COUNT);
        }
        tree.addNode(i, children[0]!, children[1]!, box);
    }
    for (let i = 0; i <= NODE_COUNT; i++) {
        tree.addLeaf(box);
    }
    tree.finish();
}

describe("BinarySpacePartitionCellTest", () => {
    it("given_aBox_when_itsCellIsMade_then_itHasItsSixSidesAndItsVolume", () => {
        // 1. Arrange
        const box = new AxisAlignedBoundingBox(new Vector3Dd(-1, -2, -3), new Vector3Dd(4, 5, 6));

        // 2. Action
        const cell = BinarySpacePartitionCell.ofBox(box, TOLERANCE);

        // 3. Assert
        expectEq(6, cell.getWallCount());
        expectFalse(cell.isEmpty());
        expectNear(5 * 7 * 9, cell.getVolume(), 1e-9);
        expectTrue(box.getMin().equals(cell.getBounds().getMin()));
        expectTrue(box.getMax().equals(cell.getBounds().getMax()));
        expectEq(8, cornerCountOf(cell, TOLERANCE));
        expectConvex(cell, 1e-12);
        for (let i = 0; i < 6; i++) {
            expectEq(BinarySpacePartitionCell.NO_PLANE, cell.getWallPlaneIndex(i));
        }
    });

    it("given_aToleranceThatIsNotPositive_when_aCellIsMade_then_itIsRejected", () => {
        expectThrow(IllegalArgumentException, () => BinarySpacePartitionCell.ofBox(BOX, 0));
        expectThrow(IllegalArgumentException, () => BinarySpacePartitionCell.ofBox(BOX, -1));
    });

    it("given_aFlatBox_when_itsCellIsMade_then_itIsEmpty", () => {
        for (let axis = 0; axis < 3; axis++) {
            const box = new AxisAlignedBoundingBox(BOX.getMin(), BOX.getMax().withComponent(axis, -8));
            expectTrue(BinarySpacePartitionCell.ofBox(box, TOLERANCE).isEmpty());
        }
    });

    it("given_aPlaneAcrossABox_when_itCutsIt_then_eachSideHasAWallOfThePlane", () => {
        // 1. Arrange: x = 4, with a normal of length 2
        const plane = new InfinitePlane(2, 0, 0, -8);

        // 2. Action
        const front = cutBox(plane, 0);
        const back = cutBox(plane, 1);

        // 3. Assert
        expectNear(4 * 16 * 16, front.getVolume(), 1e-9);
        expectNear(12 * 16 * 16, back.getVolume(), 1e-9);
        expectEq(6, front.getWallCount());
        expectEq(6, back.getWallCount());
        expectEq(0, front.getWallPlaneIndex(5));
        expectEq(0, back.getWallPlaneIndex(5));
        expectTrue(front.getWallNormal(5).epsilonEquals(new Vector3Dd(-1, 0, 0), 1e-12));
        expectTrue(back.getWallNormal(5).epsilonEquals(new Vector3Dd(1, 0, 0), 1e-12));
        expectConvex(front, 1e-9);
        expectConvex(back, 1e-9);
    });

    it("given_aPlaneThatOnlyTouchesABox_when_itCutsIt_then_oneSideIsTheBoxAndTheOtherIsEmpty", () => {
        const planes = [
            new InfinitePlane(1, 0, 0, -8),
            new InfinitePlane(1, 1, 0, -16),
            new InfinitePlane(1, 1, 1, -24),
            new InfinitePlane(0, 0, 1, -9),
        ];
        for (const plane of planes) {
            // 2. Action
            const front = cutBox(plane, 0);
            const back = cutBox(plane, 1);

            // 3. Assert
            expectTrue(front.isEmpty());
            expectEq(0, front.getVolume());
            expectTrue(AxisAlignedBoundingBox.empty().getMin().equals(front.getBounds().getMin()));
            expectEq(6, back.getWallCount());
            expectNear(16 * 16 * 16, back.getVolume(), 1e-9);
        }
    });

    it("given_aPlaneNearerThanTheTolerance_when_itCutsABox_then_theThinSideIsEmpty", () => {
        expectTrue(cutBox(new InfinitePlane(1, 0, 0, -8 + 0.5 * TOLERANCE), 0).isEmpty());
        expectFalse(cutBox(new InfinitePlane(1, 0, 0, -8 + 3 * TOLERANCE), 0).isEmpty());
    });

    it("given_aPlaneAcrossACorner_when_itCutsABox_then_theCornerIsATetrahedron", () => {
        // 2. Action
        const corner = cutBox(new InfinitePlane(1, 1, 1, -21), 0);
        const rest = cutBox(new InfinitePlane(1, 1, 1, -21), 1);

        // 3. Assert
        expectEq(4, corner.getWallCount());
        expectEq(4, cornerCountOf(corner, TOLERANCE));
        expectNear(27.0 / 6, corner.getVolume(), 1e-9);
        expectEq(7, rest.getWallCount());
        expectEq(10, cornerCountOf(rest, TOLERANCE));
        expectNear(16 * 16 * 16 - 27.0 / 6, rest.getVolume(), 1e-9);
    });

    it("given_planes_when_theirSectionIsAsked_then_itIsThePartInsideTheCell", () => {
        // 1. Arrange
        const cell = BinarySpacePartitionCell.ofBox(BOX, TOLERANCE);

        // 2. Action
        const hexagon = cell.getSection(new InfinitePlane(3, 3, 3, 0));
        const outside = cell.getSection(new InfinitePlane(0, 1, 0, -9));

        // 3. Assert
        expectEq(6, hexagon.size());
        expectTrue(outside.isEmpty());
        for (let i = 0; i < hexagon.size(); i++) {
            const corner = hexagon.get(i);
            expectNear(8 * Math.sqrt(2.0), corner.length(), 1e-9);
            expectGt(corner.crossProduct(hexagon.get((i + 1) % 6)).dotProduct(new Vector3Dd(1, 1, 1)), 0);
        }
        expectTrue(
            cutBox(new InfinitePlane(1, 0, 0, -9), 0)
                .getSection(new InfinitePlane(1, 0, 0, 0))
                .isEmpty(),
        );
    });

    it("given_aPlaneWithoutANormal_when_itCutsACell_then_itIsRejected", () => {
        expectThrow(IllegalArgumentException, () => cutBox(new InfinitePlane(0, 0, 0, 1), 0));
        expectThrow(IllegalArgumentException, () =>
            BinarySpacePartitionCell.ofBox(BOX, TOLERANCE).getSection(new InfinitePlane(0, 0, 0, 1)),
        );
    });

    it("given_aLeafOfTwoNodes_when_itsCellIsMade_then_itIsThePartOfItsParent", () => {
        // 1. Arrange: x = 0 splits the box, and y = 0 its front. The leaf 0 is behind both
        const tree = new BinarySpacePartitionTree();
        tree.addPlane(new InfinitePlane(1, 0, 0, 0));
        tree.addPlane(new InfinitePlane(0, 1, 0, 0));
        tree.addNode(0, node(1), leaf(0), BOX);
        tree.addNode(1, leaf(1), leaf(0), BOX);
        tree.addLeaf(BOX);
        tree.addLeaf(BOX);
        tree.finish();

        // 2. Action
        const ofParent = BinarySpacePartitionCell.ofElement(tree, leaf(0), TOLERANCE);
        const ofRoot = BinarySpacePartitionCell.ofElement(tree, node(0), TOLERANCE).cut(tree, node(0), 1);

        // 3. Assert
        expectNear(8 * 8 * 16, ofParent.getVolume(), 1e-9);
        expectNear(8 * 16 * 16, ofRoot.getVolume(), 1e-9);
    });

    it("given_randomTrees_when_theirCellsAreMade_then_theyFillTheBoxAndHaveTheirPoints", () => {
        let emptyLeaves = 0;
        for (let seed = 0; seed < 40; seed++) {
            // 1. Arrange
            const random = new Random(seed);
            const tree = new BinarySpacePartitionTree();
            buildRandomTree(tree, random, 1);
            let volume = 0;
            for (let i = 0; i < tree.getLeafCount(); i++) {
                // 2. Action
                const cell = BinarySpacePartitionCell.ofElement(tree, leaf(i), TOLERANCE);

                // 3. Assert
                volume += cell.getVolume();
                if (cell.isEmpty()) {
                    emptyLeaves++;
                    continue;
                }
                expectEq(i, tree.findLeaf(centerOf(cell)));
                expectConvex(cell, 10 * TOLERANCE);
                // Euler: each edge is of two walls
                expectEq(2, cornerCountOf(cell, 20 * TOLERANCE) - (sideCountOf(cell) >> 1) + cell.getWallCount());
            }
            expectNear(16 * 16 * 16, volume, 0.001);
        }
        expectGt(emptyLeaves, 0);
    }, 60000);

    it("given_randomTrees_when_aNodeIsCut_then_itsPartsAreTheCellsOfItsChildren", () => {
        const random = new Random(5);
        const tree = new BinarySpacePartitionTree();
        buildRandomTree(tree, random, 1);
        for (let i = 0; i < NODE_COUNT; i++) {
            const cell = BinarySpacePartitionCell.ofElement(tree, node(i), TOLERANCE);
            let volume = 0;
            for (let side = 0; side < 2; side++) {
                // 2. Action
                const part = cell.cut(tree, node(i), side);
                const child = BinarySpacePartitionCell.ofElement(tree, tree.getChild(node(i), side), TOLERANCE);

                // 3. Assert
                volume += part.getVolume();
                expectEq(child.getWallCount(), part.getWallCount());
                expectEq(child.getVolume(), part.getVolume());
            }
            expectNear(cell.getVolume(), volume, 1e-4);
        }
    });

    it("given_aSceneInOtherUnits_when_itsToleranceIsInThem_then_itsCellsAreTheSame", () => {
        // 1. Arrange
        const scale = 1.0 / 1024;
        const random = new Random(9);
        const sameRandom = new Random(9);
        const tree = new BinarySpacePartitionTree();
        const scaledTree = new BinarySpacePartitionTree();
        buildRandomTree(tree, random, 1);
        buildRandomTree(scaledTree, sameRandom, scale);
        for (let i = 0; i < tree.getLeafCount(); i++) {
            // 2. Action
            const cell = BinarySpacePartitionCell.ofElement(tree, leaf(i), TOLERANCE);
            const scaled = BinarySpacePartitionCell.ofElement(scaledTree, leaf(i), TOLERANCE * scale);

            // 3. Assert
            expectEq(cell.getWallCount(), scaled.getWallCount());
            for (let wall = 0; wall < cell.getWallCount(); wall++) {
                expectEq(cell.getWallPlaneIndex(wall), scaled.getWallPlaneIndex(wall));
                expectEq(cell.getWallPolygon(wall).size(), scaled.getWallPolygon(wall).size());
            }
        }
    });
});
