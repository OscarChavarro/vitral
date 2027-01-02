import { describe, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Random } from "java/util/Random.js";
import { AxisAlignedBoundingBox } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import type { BinarySpacePartitionLeafMatrix } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafMatrix.js";
import { BinarySpacePartitionLinks } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLinks.js";
import { BinarySpacePartitionPolygonBuilder } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionPolygonBuilder.js";
import { BinarySpacePartitionReachability } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionReachability.js";
import type { BinarySpacePartitionSubdivision } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionSubdivision.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { expectEq, expectTrue } from "../../../../GTestAssertions.js";

type Polygons = ArrayList<ArrayList<Vector3Dd>>;

const TOLERANCE = 1e-6;

function divide(polygons: Polygons): BinarySpacePartitionSubdivision {
    return BinarySpacePartitionPolygonBuilder.build(
        polygons,
        new AxisAlignedBoundingBox(new Vector3Dd(-2, -2, -2), new Vector3Dd(2, 2, 2)),
        TOLERANCE,
        BinarySpacePartitionPolygonBuilder.DEFAULT_SPLIT_WEIGHT,
    );
}

function wall(x: number, y0: number, y1: number): ArrayList<Vector3Dd> {
    return new ArrayList<Vector3Dd>([
        new Vector3Dd(x, y0, -2),
        new Vector3Dd(x, y1, -2),
        new Vector3Dd(x, y1, 2),
        new Vector3Dd(x, y0, 2),
    ]);
}

/* Three walls across x, in -1, 0 and 1, each one with an opening 0.5 wide from the given y */
function walls(...starts: number[]): Polygons {
    const polygons = new ArrayList<ArrayList<Vector3Dd>>();
    starts.forEach((start, i) => {
        polygons.add(wall(i - 1, -2, start));
        polygons.add(wall(i - 1, start + 0.5, 2));
    });
    return polygons;
}

function reachOf(
    subdivision: BinarySpacePartitionSubdivision,
    polygons: Polygons,
    isThroughPolygons: boolean,
): BinarySpacePartitionLeafMatrix {
    const links = BinarySpacePartitionLinks.ofSubdivision(subdivision, polygons);
    const ways = new ArrayList<number>();
    for (let i = 0; i < links.getLinkCount(); i++) {
        if (isThroughPolygons || links.getLink(i).isOpen()) {
            ways.add(i);
        }
    }
    return BinarySpacePartitionReachability.findReachable(subdivision.getTree(), links, ways, TOLERANCE);
}

function leafAt(subdivision: BinarySpacePartitionSubdivision, x: number): number {
    return subdivision.getTree().findLeaf(new Vector3Dd(x, 0, 0));
}

function volumeOf(a: Vector3Dd, b: Vector3Dd, c: Vector3Dd, d: Vector3Dd): number {
    return b.subtract(a).crossProduct(c.subtract(a)).dotProduct(d.subtract(a));
}

/* Whether a segment goes through a triangle */
function crosses(start: Vector3Dd, end: Vector3Dd, triangle: ArrayList<Vector3Dd>): boolean {
    const a = triangle.get(0);
    const b = triangle.get(1);
    const c = triangle.get(2);
    if (volumeOf(a, b, c, start) * volumeOf(a, b, c, end) > 0) {
        return false;
    }
    const first = volumeOf(start, end, a, b);
    return first * volumeOf(start, end, b, c) >= 0 && first * volumeOf(start, end, c, a) >= 0;
}

function pointAtRandom(random: Random): Vector3Dd {
    const x = 4 * random.nextDouble() - 2;
    const y = 4 * random.nextDouble() - 2;
    return new Vector3Dd(x, y, 4 * random.nextDouble() - 2);
}

describe("BinarySpacePartitionReachabilityTest", () => {
    it("given_openingsInALine_when_searched_then_allIsReached", () => {
        const polygons = walls(0, 0, 0);
        const subdivision = divide(polygons);

        const reach = reachOf(subdivision, polygons, false);

        expectEq(subdivision.getTree().getLeafCount(), 4);
        expectTrue(reach.contains(leafAt(subdivision, -1.5), leafAt(subdivision, 1.5)));
    });

    /* The line through the first two openings arrives to the third wall far from its opening */
    it("given_openingsOutOfLine_when_searched_then_theLastIsNotReached", () => {
        const polygons = walls(-1.9, 1.4, -1.9);
        const subdivision = divide(polygons);

        const reach = reachOf(subdivision, polygons, false);

        const leaves = [-1.5, -0.5, 0.5, 1.5].map((x) => leafAt(subdivision, x));
        leaves.forEach((from, i) => {
            leaves.forEach((to, j) => {
                expectEq(reach.contains(from, to), (i !== 0 || j !== 3) && (i !== 3 || j !== 0), `${i} ${j}`);
            });
        });
    });

    it("given_theWays_when_searched_then_onlyTheyAreCrossed", () => {
        const polygons = walls(-1.9, 1.4, -1.9);
        const subdivision = divide(polygons);
        const links = BinarySpacePartitionLinks.ofSubdivision(subdivision, polygons);

        const none = BinarySpacePartitionReachability.findReachable(
            subdivision.getTree(),
            links,
            new ArrayList<number>(),
            TOLERANCE,
        );
        const all = reachOf(subdivision, polygons, true);

        for (let i = 0; i < 4; i++) {
            for (let j = 0; j < 4; j++) {
                expectEq(none.contains(i, j), i === j);
                expectTrue(all.contains(i, j));
            }
        }
    });

    it("given_trianglesAtRandom_when_aSegmentIsFree_then_itsEndsReachEachOther", () => {
        for (let seed = 0; seed < 10; seed++) {
            const random = new Random(seed);
            const polygons = new ArrayList<ArrayList<Vector3Dd>>();
            for (let i = 0; i < 5; i++) {
                const triangle = new ArrayList<Vector3Dd>();
                for (let j = 0; j < 3; j++) {
                    triangle.add(pointAtRandom(random));
                }
                polygons.add(triangle);
            }
            const subdivision = divide(polygons);
            const reach = reachOf(subdivision, polygons, false);
            for (let i = 0; i < 2000; i++) {
                const start = pointAtRandom(random);
                const end = pointAtRandom(random);
                const isFree = ![...polygons].some((triangle) => crosses(start, end, triangle));
                const first = subdivision.getTree().findLeaf(start);
                const last = subdivision.getTree().findLeaf(end);
                expectTrue(!isFree || reach.contains(first, last), `${seed} ${i}`);
                expectEq(reach.contains(first, last), reach.contains(last, first));
            }
        }
    });
});
