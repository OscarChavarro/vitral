import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Random } from "java/util/Random.js";
import { AxisAlignedBoundingBox } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { BinarySpacePartitionElement } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.js";
import { BinarySpacePartitionPolygonBuilder } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionPolygonBuilder.js";
import type { BinarySpacePartitionSubdivision } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionSubdivision.js";
import { BinarySpacePartitionValidator } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionValidator.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { expectEq, expectFalse, expectNear, expectThrow, expectTrue } from "../../../../GTestAssertions.js";

const TOLERANCE = 1e-6;
const WEIGHT = BinarySpacePartitionPolygonBuilder.DEFAULT_SPLIT_WEIGHT;

function polygon(...corners: Vector3Dd[]): ArrayList<Vector3Dd> {
    return new ArrayList<Vector3Dd>(corners);
}

function domain(halfSide: number): AxisAlignedBoundingBox {
    return new AxisAlignedBoundingBox(
        new Vector3Dd(-halfSide, -halfSide, -halfSide),
        new Vector3Dd(halfSide, halfSide, halfSide),
    );
}

/* The six faces of a box */
function addBox(polygons: ArrayList<ArrayList<Vector3Dd>>, low: Vector3Dd, high: Vector3Dd): void {
    const ends = [
        [low.x(), low.y(), low.z()],
        [high.x(), high.y(), high.z()],
    ];
    for (let axis = 0; axis < 3; axis++) {
        for (let side = 0; side < 2; side++) {
            const face = new ArrayList<Vector3Dd>();
            for (const corner of [
                [0, 0],
                [1, 0],
                [1, 1],
                [0, 1],
            ]) {
                const point = [0, 0, 0];
                point[axis] = ends[side]![axis]!;
                point[(axis + 1) % 3] = ends[corner[0]!]![(axis + 1) % 3]!;
                point[(axis + 2) % 3] = ends[corner[1]!]![(axis + 2) % 3]!;
                face.add(new Vector3Dd(point[0]!, point[1]!, point[2]!));
            }
            polygons.add(face);
        }
    }
}

function buildValid(
    polygons: ArrayList<ArrayList<Vector3Dd>>,
    box: AxisAlignedBoundingBox,
): BinarySpacePartitionSubdivision {
    const result = BinarySpacePartitionPolygonBuilder.build(polygons, box, TOLERANCE, WEIGHT);
    expect(BinarySpacePartitionValidator.validate(result, polygons).toArray()).toEqual([]);
    return result;
}

/** `BinarySpacePartitionPolygonBuilder`, `BinarySpacePartitionSubdivision` and `BinarySpacePartitionValidator` */
describe("BinarySpacePartitionPolygonBuilderTest", () => {
    it("given_noPolygons_when_built_then_theDomainIsTheOnlyCell", () => {
        const result = buildValid(new ArrayList<ArrayList<Vector3Dd>>(), domain(2));

        expectEq(0, result.getTree().getNodeCount());
        expectEq(1, result.getTree().getLeafCount());
        expectEq(0, result.getDepth());
        expectNear(64, result.makeCell(0).getVolume(), 1e-9);
    });

    /* The model Box of [FUNK1998] */
    it("given_theFacesOfABox_when_built_then_hasSevenCells_andTheInnerOneHasAllTheFaces", () => {
        const polygons = new ArrayList<ArrayList<Vector3Dd>>();
        addBox(polygons, new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));

        const result = buildValid(polygons, domain(2));

        expectEq(7, result.getTree().getLeafCount());
        expectEq(6, result.getTree().getPlaneCount());
        const inner = result.getTree().findLeaf(new Vector3Dd());
        expect(result.getPolygonsOf(inner).toArray()).toEqual([0, 1, 2, 3, 4, 5]);
        expectNear(8, result.makeCell(inner).getVolume(), 1e-9);
    });

    it("given_twoPolygonsInOnePlane_when_built_then_onePlaneDividesBoth", () => {
        const polygons = new ArrayList<ArrayList<Vector3Dd>>();
        polygons.add(polygon(new Vector3Dd(-1, -1, 0), new Vector3Dd(-0.5, -1, 0), new Vector3Dd(-1, 1, 0)));
        // It looks to the other side
        polygons.add(polygon(new Vector3Dd(0.5, -1, 0), new Vector3Dd(1, 1, 0), new Vector3Dd(1, -1, 0)));

        const result = buildValid(polygons, domain(2));

        expectEq(1, result.getTree().getPlaneCount());
        expectEq(2, result.getTree().getLeafCount());
        expectEq(result.getPlaneIndexOf(0), result.getPlaneIndexOf(1));
        expect(result.getPolygonsOf(0).toArray()).toEqual([0, 1]);
        expect(result.getPolygonsOf(1).toArray()).toEqual([0, 1]);
    });

    it("given_polygonsThatCross_when_built_then_noneCrossesACell", () => {
        const polygons = new ArrayList<ArrayList<Vector3Dd>>();
        polygons.add(
            polygon(new Vector3Dd(-1, -1, 0), new Vector3Dd(1, -1, 0), new Vector3Dd(1, 1, 0), new Vector3Dd(-1, 1, 0)),
        );
        polygons.add(
            polygon(new Vector3Dd(0, -1, -1), new Vector3Dd(0, 1, -1), new Vector3Dd(0, 1, 1), new Vector3Dd(0, -1, 1)),
        );

        expectEq(4, buildValid(polygons, domain(2)).getTree().getLeafCount());
    });

    it("given_aPolygonInASideOfTheDomain_when_built_then_itDoesNotDivide_andIsOfItsCell", () => {
        const polygons = new ArrayList<ArrayList<Vector3Dd>>();
        polygons.add(polygon(new Vector3Dd(-1, -1, 2), new Vector3Dd(1, -1, 2), new Vector3Dd(0, 1, 2)));

        const result = BinarySpacePartitionPolygonBuilder.build(polygons, domain(2), TOLERANCE, WEIGHT);

        expectEq(1, result.getTree().getLeafCount());
        expect(result.getPolygonsOf(0).toArray()).toEqual([0]);
    });

    it("given_trianglesAtRandom_when_built_then_theValidatorPasses_andTheTreeIsAlwaysTheSame", () => {
        for (let seed = 0; seed < 20; seed++) {
            const random = new Random(seed);
            const polygons = new ArrayList<ArrayList<Vector3Dd>>();
            for (let i = 0; i < 12; i++) {
                const corners = new ArrayList<Vector3Dd>();
                for (let j = 0; j < 3; j++) {
                    corners.add(
                        new Vector3Dd(
                            2 * random.nextDouble() - 1,
                            2 * random.nextDouble() - 1,
                            2 * random.nextDouble() - 1,
                        ),
                    );
                }
                polygons.add(corners);
            }
            const tree = buildValid(polygons, domain(1.5)).getTree();
            const again = BinarySpacePartitionPolygonBuilder.build(polygons, domain(1.5), TOLERANCE, WEIGHT).getTree();
            expectEq(tree.getLeafCount(), again.getLeafCount());
            for (let i = 0; i < tree.getNodeCount(); i++) {
                const node = BinarySpacePartitionElement.ofNode(i);
                expectEq(tree.getPlaneIndexOf(node), again.getPlaneIndexOf(node));
            }
        }
    }, 60000);

    it("given_wrongInput_when_built_then_isRefused", () => {
        const line = new ArrayList<ArrayList<Vector3Dd>>();
        line.add(polygon(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0.5, 0, 0)));
        const bent = new ArrayList<ArrayList<Vector3Dd>>();
        bent.add(
            polygon(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(1, 1, 0.5), new Vector3Dd(0, 1, 0)),
        );
        const far = new ArrayList<ArrayList<Vector3Dd>>();
        far.add(polygon(new Vector3Dd(0, 0, 0), new Vector3Dd(3, 0, 0), new Vector3Dd(0, 1, 0)));
        for (const wrong of [line, bent, far]) {
            expectThrow(IllegalArgumentException, () =>
                BinarySpacePartitionPolygonBuilder.build(wrong, domain(2), TOLERANCE, WEIGHT),
            );
        }
        expectThrow(IllegalArgumentException, () =>
            BinarySpacePartitionPolygonBuilder.build(new ArrayList<ArrayList<Vector3Dd>>(), domain(2), 0, WEIGHT),
        );
        expectThrow(IllegalArgumentException, () =>
            BinarySpacePartitionPolygonBuilder.build(
                new ArrayList<ArrayList<Vector3Dd>>(),
                domain(1e-7),
                TOLERANCE,
                WEIGHT,
            ),
        );
    });

    it("given_aTreeOfOtherPolygons_when_validated_then_hasProblems", () => {
        const polygons = new ArrayList<ArrayList<Vector3Dd>>();
        addBox(polygons, new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));
        const result = BinarySpacePartitionPolygonBuilder.build(polygons, domain(2), TOLERANCE, WEIGHT);
        const others = new ArrayList<ArrayList<Vector3Dd>>(polygons);
        others.set(0, polygon(new Vector3Dd(0, -1, -1), new Vector3Dd(0, 1, -1), new Vector3Dd(0, 1, 1)));

        const problems = BinarySpacePartitionValidator.validate(result, others);

        expectFalse(problems.isEmpty());
        expectTrue(problems.toArray().every((problem) => problem.includes("polygon 0")));
    });
});
