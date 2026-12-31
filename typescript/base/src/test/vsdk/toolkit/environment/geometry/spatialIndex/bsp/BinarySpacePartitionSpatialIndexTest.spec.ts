import { describe, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Random } from "java/util/Random.js";
import { AxisAlignedBoundingBox } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { LinearSpatialIndex } from "vsdk/toolkit/environment/geometry/spatialIndex/LinearSpatialIndex.js";
import type { PrimitiveRayTest } from "vsdk/toolkit/environment/geometry/spatialIndex/PrimitiveRayTest.js";
import type { SpatialIndex } from "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndex.js";
import { SpatialIndexWorkspace } from "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexWorkspace.js";
import { SpatialQueryMode } from "vsdk/toolkit/environment/geometry/spatialIndex/SpatialQueryMode.js";
import { BinarySpacePartitionElement } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.js";
import { BinarySpacePartitionSpatialIndex } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionSpatialIndex.js";
import { BinarySpacePartitionTree } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.js";
import { InfinitePlane } from "vsdk/toolkit/environment/geometry/surface/InfinitePlane.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import {
    expectEq,
    expectFalse,
    expectGe,
    expectGt,
    expectLe,
    expectLt,
    expectNe,
    expectTrue,
} from "../../../../GTestAssertions.js";

const BOX = new AxisAlignedBoundingBox(new Vector3Dd(-8, -8, -8), new Vector3Dd(8, 8, 8));
const INFINITE = Number.POSITIVE_INFINITY;

function node(index: number): BinarySpacePartitionElement {
    return BinarySpacePartitionElement.ofNode(index);
}

function leaf(index: number): BinarySpacePartitionElement {
    return BinarySpacePartitionElement.ofLeaf(index);
}

/* Balls, and flat rectangles across an axis, which can be on the planes of a tree */
class Scene {
    private readonly places = new ArrayList<Vector3Dd>();
    private readonly radii = new ArrayList<number>();
    // The axis across a rectangle, or -1 for a ball
    private readonly axes = new ArrayList<number>();
    private readonly boxes = new ArrayList<number>();

    public add(place: Vector3Dd, radius: number, axis: number): void {
        this.places.add(place);
        this.radii.add(radius);
        this.axes.add(axis);
        for (let k = 0; k < 6; k++) {
            const size = k % 3 === axis ? 0 : radius;
            this.boxes.add(place.component(k % 3) + (k < 3 ? -size : size) + (k < 3 ? -1e-9 : 1e-9));
        }
    }

    public getCount(): number {
        return this.places.size();
    }

    public getBoxes(): ArrayList<number> {
        return this.boxes;
    }

    /* The first place where a ray crosses an object, from `minimumT` */
    public cross(object: number, ray: Ray, minimumT: number, tRef: number[]): boolean {
        const way = ray.getOrigin().subtract(this.places.get(object));
        const direction = ray.getDirection();
        const radius = this.radii.get(object);
        const axis = this.axes.get(object);
        if (axis >= 0) {
            if (direction.component(axis) === 0) {
                return false;
            }
            tRef[0] = -way.component(axis) / direction.component(axis);
            const point = way.add(direction.multiply(tRef[0]));
            return (
                tRef[0] >= minimumT &&
                Math.abs(point.component((axis + 1) % 3)) <= radius &&
                Math.abs(point.component((axis + 2) % 3)) <= radius
            );
        }
        const a = direction.dotProduct(direction);
        const b = way.dotProduct(direction);
        const discriminant = b * b - a * (way.dotProduct(way) - radius * radius);
        if (discriminant < 0 || a === 0) {
            return false;
        }
        const half = Math.sqrt(discriminant);
        tRef[0] = (-b - half) / a >= minimumT ? (-b - half) / a : (-b + half) / a;
        return tRef[0] >= minimumT;
    }
}

/* The one with the lowest number wins when several are at the same distance */
class SceneTest implements PrimitiveRayTest {
    private readonly scene: Scene;
    private readonly ray: Ray;
    private accepted: number;
    private readonly tested: ArrayList<number>;

    public constructor(scene: Scene, ray: Ray) {
        this.scene = scene;
        this.ray = ray;
        this.accepted = -1;
        this.tested = new ArrayList<number>();
    }

    public getTested(): ArrayList<number> {
        return this.tested;
    }

    public test(primitive: number, minimumT: number, maximumT: number, hitTRef: number[]): boolean {
        this.tested.add(primitive);
        const t: number[] = [0];
        if (
            !this.scene.cross(primitive, this.ray, minimumT, t) ||
            t[0]! > maximumT ||
            (t[0] === maximumT && this.accepted >= 0 && primitive > this.accepted)
        ) {
            return false;
        }
        this.accepted = primitive;
        hitTRef[0] = t[0]!;
        return true;
    }
}

function coordinate(random: Random): number {
    return 16 * random.nextDouble() - 8;
}

function randomPoint(random: Random): Vector3Dd {
    return new Vector3Dd(coordinate(random), coordinate(random), coordinate(random));
}

function wholePoint(random: Random): Vector3Dd {
    return new Vector3Dd(random.nextInt(17) - 8, random.nextInt(17) - 8, random.nextInt(17) - 8);
}

function fill(scene: Scene, random: Random, count: number): void {
    for (let i = 0; i < count; i++) {
        if (i % 2 === 0) {
            scene.add(randomPoint(random), 0.2 + random.nextDouble(), -1);
        } else {
            scene.add(wholePoint(random), 1 + random.nextInt(2), random.nextInt(3));
        }
    }
}

/* Half of the planes are across an axis at a whole number, where the rectangles are. Two branches share a leaf */
function buildRandomTree(tree: BinarySpacePartitionTree, random: Random): void {
    const NODES = 63;
    for (let i = 0; i < NODES; i++) {
        const isAcross = i % 2 === 0;
        tree.addPlane(
            new InfinitePlane(
                isAcross ? new Vector3Dd().withComponent(random.nextInt(3), i % 4 === 0 ? 1 : -1) : randomPoint(random),
                isAcross ? wholePoint(random) : randomPoint(random),
            ),
        );
        const child = 2 * i + 1;
        tree.addNode(
            i,
            child < NODES ? node(child) : leaf(child === 2 * NODES - 1 ? 0 : child - NODES),
            child < NODES ? node(child + 1) : leaf(child + 1 === 2 * NODES ? 0 : child + 1 - NODES),
            BOX,
        );
    }
    for (let i = 0; i <= NODES; i++) {
        tree.addLeaf(BOX);
    }
    tree.finish();
}

/* In any direction, or along the axes and the planes, from out of the scene or from inside */
function randomRay(random: Random): Ray {
    const kind = random.nextInt(4);
    if (kind === 0) {
        return Ray.fromAffine(
            wholePoint(random),
            new Vector3Dd().withComponent(random.nextInt(3), random.nextInt(2) * 2 - 1),
        );
    }
    if (kind === 1) {
        return Ray.fromAffine(wholePoint(random), wholePoint(random).subtract(wholePoint(random)));
    }
    return Ray.fromAffine(randomPoint(random).multiply(kind === 2 ? 1 : 3), randomPoint(random));
}

/** @return how many tests of a primitive the index did */
function expectAnswersOfLinearIndex(scene: Scene, index: SpatialIndex, random: Random): number {
    // 1. Arrange
    const linear = new LinearSpatialIndex(scene.getCount());
    const linearWorkspace = new SpatialIndexWorkspace(linear.getWorkspaceSize());
    const workspace = new SpatialIndexWorkspace(index.getWorkspaceSize());
    expectEq(scene.getCount(), index.getNumberOfPrimitives());
    let hits = 0;
    const RAYS = 1000;
    for (let i = 0; i < RAYS; i++) {
        const ray = randomRay(random);
        const minimumT = i % 3 === 0 ? 0.25 : 0;
        const maximumT = i % 5 === 0 ? 1.5 : i % 5 === 1 ? 1e30 : INFINITE;
        const linearTest = new SceneTest(scene, ray);
        const closestTest = new SceneTest(scene, ray);
        const anyTest = new SceneTest(scene, ray);

        // 2. Action
        const expected = linear.query(
            ray,
            minimumT,
            maximumT,
            SpatialQueryMode.CLOSEST_HIT,
            linearTest,
            linearWorkspace,
        );
        const closest = index.query(ray, minimumT, maximumT, SpatialQueryMode.CLOSEST_HIT, closestTest, workspace);
        const any = index.query(ray, minimumT, maximumT, SpatialQueryMode.ANY_HIT, anyTest, workspace);

        // 3. Assert
        expectEq(expected.getPrimitive(), closest.getPrimitive(), `ray ${i}`);
        expectEq(expected.hasHit(), any.hasHit(), `ray ${i}`);
        if (expected.hasHit()) {
            hits++;
            expectEq(expected.getParameter(), closest.getParameter());
            expectGe(any.getParameter(), expected.getParameter());
        }
        const isTested = new ArrayList<boolean>(scene.getCount());
        for (let k = 0; k < scene.getCount(); k++) {
            isTested.add(false);
        }
        let isRepeated = false;
        for (let k = 0; k < closestTest.getTested().size(); k++) {
            isRepeated = isRepeated || isTested.get(closestTest.getTested().get(k));
            isTested.set(closestTest.getTested().get(k), true);
        }
        expectFalse(isRepeated, "a primitive is tested twice");
    }
    expectGt(hits, RAYS / 10);
    expectGt(workspace.getNodeVisits(), 0);
    return workspace.getPrimitiveTests();
}

describe("BinarySpacePartitionSpatialIndexTest", () => {
    it("given_aTreeOfTheProgram_when_raysAreAsked_then_itAnswersAsTheLinearIndex", () => {
        let tests = 0;
        for (let seed = 0; seed < 20; seed++) {
            const random = new Random(seed);
            const scene = new Scene();
            fill(scene, random, 200);
            const tree = new BinarySpacePartitionTree();
            buildRandomTree(tree, random);
            const index = new BinarySpacePartitionSpatialIndex(tree, scene.getBoxes(), new ArrayList<number>());
            expectTrue(tree === index.getTree());
            tests += expectAnswersOfLinearIndex(scene, index, random);
        }
        // 2 queries, 1000 rays, 200 objects and 20 scenes: it does not test half of them
        expectLt(tests, (2 * 1000 * 200 * 20) / 2);
    }, 60000);

    it("given_aTreeMadeForTheBoxes_when_raysAreAsked_then_itAnswersAsTheLinearIndex", () => {
        let tests = 0;
        for (let seed = 0; seed < 20; seed++) {
            const random = new Random(seed);
            const scene = new Scene();
            fill(scene, random, 200);
            const index = new BinarySpacePartitionSpatialIndex(
                scene.getBoxes(),
                new ArrayList<number>(),
                1 + (seed % 5),
            );
            tests += expectAnswersOfLinearIndex(scene, index, random);
        }
        // It tests less than one of each ten
        expectLt(tests, (2 * 1000 * 200 * 20) / 10);
    }, 60000);

    it("given_someObjectsWithoutABox_when_raysAreAsked_then_theyAreTestedFirst", () => {
        // 1. Arrange
        const random = new Random(7);
        const scene = new Scene();
        fill(scene, random, 60);
        const unbounded = new ArrayList<number>();
        unbounded.add(5);
        unbounded.add(3);
        unbounded.add(5);
        unbounded.add(-1);
        unbounded.add(60);
        const index = new BinarySpacePartitionSpatialIndex(scene.getBoxes(), unbounded);
        const workspace = new SpatialIndexWorkspace(index.getWorkspaceSize());
        const away = Ray.fromAffine(new Vector3Dd(100, 100, 100), new Vector3Dd(1, 0, 0));
        const test = new SceneTest(scene, away);

        // 2. Action
        const result = index.query(away, 0, INFINITE, SpatialQueryMode.CLOSEST_HIT, test, workspace);

        // 3. Assert: only them, once
        expectFalse(result.hasHit());
        expectEq(2, test.getTested().size());
        expectEq(5, test.getTested().get(0));
        expectEq(3, test.getTested().get(1));
        for (let i = 0; i < index.getTree().getLeafCount(); i++) {
            for (let k = 0; k < index.getObjects().getCount(i); k++) {
                expectNe(5, index.getObjects().getObject(i, k));
                expectNe(3, index.getObjects().getObject(i, k));
            }
        }
        expectAnswersOfLinearIndex(scene, index, random);
    });

    it("given_aHitOnAnObjectWithoutABox_when_anyHitIsGood_then_theQueryEnds", () => {
        const scene = new Scene();
        scene.add(new Vector3Dd(4, 0, 0), 1, -1);
        scene.add(new Vector3Dd(2, 0, 0), 1, -1);
        const unbounded = new ArrayList<number>();
        unbounded.add(0);
        const index = new BinarySpacePartitionSpatialIndex(scene.getBoxes(), unbounded);
        const workspace = new SpatialIndexWorkspace(index.getWorkspaceSize());
        const ray = Ray.fromAffine(new Vector3Dd(), new Vector3Dd(1, 0, 0));
        const anyTest = new SceneTest(scene, ray);
        const closestTest = new SceneTest(scene, ray);

        expectEq(0, index.query(ray, 0, 100, SpatialQueryMode.ANY_HIT, anyTest, workspace).getPrimitive());
        expectEq(1, anyTest.getTested().size());
        expectEq(1, index.query(ray, 0, 100, SpatialQueryMode.CLOSEST_HIT, closestTest, workspace).getPrimitive());
    });

    it("given_aRowOfBalls_when_theClosestIsFound_then_theOnesBehindAreNotTested", () => {
        const scene = new Scene();
        for (let i = 0; i < 64; i++) {
            scene.add(new Vector3Dd(4 * i, 0, 0), 1, -1);
        }
        const index = new BinarySpacePartitionSpatialIndex(scene.getBoxes(), new ArrayList<number>());
        const workspace = new SpatialIndexWorkspace(index.getWorkspaceSize());
        const ray = Ray.fromAffine(new Vector3Dd(-10, 0, 0), new Vector3Dd(1, 0, 0));
        const test = new SceneTest(scene, ray);

        const result = index.query(ray, 0, INFINITE, SpatialQueryMode.CLOSEST_HIT, test, workspace);

        expectEq(0, result.getPrimitive());
        expectEq(9, result.getParameter());
        expectLe(test.getTested().size(), BinarySpacePartitionSpatialIndex.DEFAULT_MAXIMUM_LEAF_SIZE);
    });

    it("given_noObjects_when_aRayIsAsked_then_thereIsNoHit", () => {
        const scene = new Scene();
        const index = new BinarySpacePartitionSpatialIndex(scene.getBoxes(), new ArrayList<number>());
        const workspace = new SpatialIndexWorkspace(index.getWorkspaceSize());
        const ray = Ray.fromAffine(new Vector3Dd(), new Vector3Dd(1, 0, 0));
        const test = new SceneTest(scene, ray);

        expectFalse(index.query(ray, 0, INFINITE, SpatialQueryMode.CLOSEST_HIT, test, workspace).hasHit());
        expectEq(0, index.getNumberOfPrimitives());
        expectEq(1, index.getTree().getLeafCount());
    });

    it("given_equalObjects_when_theTreeIsMade_then_itEnds", () => {
        const scene = new Scene();
        for (let i = 0; i < 100; i++) {
            scene.add(new Vector3Dd(1, 2, 3), 1, -1);
        }
        const index = new BinarySpacePartitionSpatialIndex(scene.getBoxes(), new ArrayList<number>(), 0);
        const workspace = new SpatialIndexWorkspace(index.getWorkspaceSize());
        const ray = Ray.fromAffine(new Vector3Dd(1, 2, -5), new Vector3Dd(0, 0, 1));
        const test = new SceneTest(scene, ray);

        const result = index.query(ray, 0, INFINITE, SpatialQueryMode.CLOSEST_HIT, test, workspace);

        expectEq(0, result.getPrimitive());
        expectEq(100, test.getTested().size());
    });

    it("given_boxesWithoutThickness_when_theTreeIsMade_then_theyAreFound", () => {
        // 1. Arrange: a floor, as pieces of a square at z = 0 whose boxes have no margin
        const scene = new Scene();
        const boxes = new ArrayList<number>();
        for (let i = 0; i < 64; i++) {
            const place = new Vector3Dd(2 * (i % 8), 2 * (i >> 3), 0);
            scene.add(place, 1, 2);
            for (let k = 0; k < 6; k++) {
                boxes.add(place.component(k % 3) + (k % 3 === 2 ? 0 : k < 3 ? -1 : 1));
            }
        }
        const index: SpatialIndex = new BinarySpacePartitionSpatialIndex(boxes, new ArrayList<number>());
        const workspace = new SpatialIndexWorkspace(index.getWorkspaceSize());
        for (let i = 0; i < 64; i++) {
            const ray = Ray.fromAffine(
                new Vector3Dd(2 * (i % 8) + 0.25, 2 * (i >> 3) - 0.5, 5),
                new Vector3Dd(0, 0, -1),
            );
            const test = new SceneTest(scene, ray);

            // 2. Action
            const result = index.query(ray, 0, INFINITE, SpatialQueryMode.CLOSEST_HIT, test, workspace);

            // 3. Assert
            expectEq(i, result.getPrimitive());
        }
    });

    it("given_aHitBeforeTheTree_when_theClosestIsFound_then_theTreeIsNotVisited", () => {
        const scene = new Scene();
        scene.add(new Vector3Dd(4, 0, 0), 1, -1);
        scene.add(new Vector3Dd(20, 0, 0), 1, -1);
        const unbounded = new ArrayList<number>();
        unbounded.add(0);
        const index = new BinarySpacePartitionSpatialIndex(scene.getBoxes(), unbounded);
        const workspace = new SpatialIndexWorkspace(index.getWorkspaceSize());
        const ray = Ray.fromAffine(new Vector3Dd(), new Vector3Dd(1, 0, 0));
        const test = new SceneTest(scene, ray);

        expectEq(0, index.query(ray, 0, INFINITE, SpatialQueryMode.CLOSEST_HIT, test, workspace).getPrimitive());
        expectEq(1, test.getTested().size());
    });
});
