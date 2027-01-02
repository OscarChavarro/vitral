import { describe, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Random } from "java/util/Random.js";
import { AxisAlignedBoundingBox } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { BinarySpacePartitionElement } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionElement.js";
import { BinarySpacePartitionLinks } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLinks.js";
import { BinarySpacePartitionLinkValidator } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLinkValidator.js";
import { BinarySpacePartitionPolygonBuilder } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionPolygonBuilder.js";
import type { BinarySpacePartitionSubdivision } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionSubdivision.js";
import { BinarySpacePartitionTree } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.js";
import { _ConvexPolygon } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_ConvexPolygon.js";
import { InfinitePlane } from "vsdk/toolkit/environment/geometry/surface/InfinitePlane.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { expectEq, expectFalse, expectNear, expectThrow, expectTrue } from "../../../../GTestAssertions.js";

/* `BinarySpacePartitionLinks` and `BinarySpacePartitionLinkValidator` */

type Polygons = ArrayList<ArrayList<Vector3Dd>>;

const TOLERANCE = 1e-6;

function polygon(...numbers: number[]): ArrayList<Vector3Dd> {
    const corners = new ArrayList<Vector3Dd>();
    for (let i = 0; i < numbers.length; i += 3) {
        corners.add(new Vector3Dd(numbers[i]!, numbers[i + 1]!, numbers[i + 2]!));
    }
    return corners;
}

function polygonsOf(...list: ArrayList<Vector3Dd>[]): Polygons {
    return new ArrayList<ArrayList<Vector3Dd>>(list);
}

/* A rectangle in the plane z = 0 */
function rectangle(x0: number, y0: number, x1: number, y1: number): ArrayList<Vector3Dd> {
    return polygon(x0, y0, 0, x1, y0, 0, x1, y1, 0, x0, y1, 0);
}

/* The six faces of the cube from -1 to 1 */
function cube(): Polygons {
    return polygonsOf(
        polygon(-1, -1, -1, 1, -1, -1, 1, 1, -1, -1, 1, -1),
        polygon(-1, -1, 1, 1, -1, 1, 1, 1, 1, -1, 1, 1),
        polygon(-1, -1, -1, 1, -1, -1, 1, -1, 1, -1, -1, 1),
        polygon(-1, 1, -1, 1, 1, -1, 1, 1, 1, -1, 1, 1),
        polygon(-1, -1, -1, -1, 1, -1, -1, 1, 1, -1, -1, 1),
        polygon(1, -1, -1, 1, 1, -1, 1, 1, 1, 1, -1, 1),
    );
}

function divide(polygons: Polygons): BinarySpacePartitionSubdivision {
    return BinarySpacePartitionPolygonBuilder.build(
        polygons,
        new AxisAlignedBoundingBox(new Vector3Dd(-2, -2, -2), new Vector3Dd(2, 2, 2)),
        TOLERANCE,
        BinarySpacePartitionPolygonBuilder.DEFAULT_SPLIT_WEIGHT,
    );
}

function linkValid(polygons: Polygons): BinarySpacePartitionLinks {
    const subdivision = divide(polygons);
    const links = BinarySpacePartitionLinks.ofSubdivision(subdivision, polygons);
    const problems = BinarySpacePartitionLinkValidator.validate(subdivision, links, polygons);
    expectTrue(problems.isEmpty(), [...problems].join("; "));
    return links;
}

function areaOf(links: BinarySpacePartitionLinks, ...polygons: number[]): number {
    let area = 0;
    for (let i = 0; i < links.getLinkCount(); i++) {
        if ([...links.getLink(i).getPolygons()].join() === polygons.join()) {
            area += _ConvexPolygon.areaOf(links.getLink(i).getCorners());
        }
    }
    return area;
}

describe("BinarySpacePartitionLinksTest", () => {
    /* The model Box of [FUNK1998] */
    it("given_theFacesOfABox_when_linked_then_hasTheEighteenLinksOfThePaper", () => {
        const links = linkValid(cube());

        expectEq(links.getLinkCount(), 18);
        expectEq(links.getOpenLinkCount(), 12);
        const inner = divide(cube()).getTree().findLeaf(new Vector3Dd());
        expectEq(links.getLinksOf(inner).size(), 6);
        for (const link of links.getLinksOf(inner)) {
            expectFalse(links.getLink(link).isOpen());
            expectTrue(links.getLinksOf(links.getLink(link).getOtherLeaf(inner)).contains(link));
        }
    });

    it("given_aPolygonInTheMiddle_when_linked_then_theRestIsOpen", () => {
        const links = linkValid(polygonsOf(rectangle(-1, -1, 1, 1)));

        expectEq(links.getLinkCount(), 5);
        expectNear(areaOf(links, 0), 4, 1e-9);
        expectNear(areaOf(links), 12, 1e-9);
    });

    it("given_polygonsOneOverOther_when_linked_then_thePartOfBothHasBoth", () => {
        const links = linkValid(
            polygonsOf(
                rectangle(-1, -1, 0.5, 1),
                polygon(0, -1, 0, 0, 1, 0, 1, 1, 0, 1, -1, 0),
                rectangle(1.5, 1.5, 2, 2),
            ),
        );

        expectNear(areaOf(links, 0), 2, 1e-9);
        expectNear(areaOf(links, 1), 1, 1e-9);
        expectNear(areaOf(links, 0, 1), 1, 1e-9);
        expectNear(areaOf(links, 2), 0.25, 1e-9);
    });

    it("given_aWallWithItsCell_when_linked_then_theWayGoesThroughTheWall", () => {
        const polygons = polygonsOf(
            polygon(0, -2, -2, 0, 2, -2, 0, 2, 2, 0, -2, 2),
            polygon(0.1, -2, -2, 0.1, 2, -2, 0.1, 2, 2, 0.1, -2, 2),
        );

        const links = linkValid(polygons);

        const tree = divide(polygons).getTree();
        const inner = tree.findLeaf(new Vector3Dd(0.05, 0, 0));
        expectEq(links.getLinkCount(), 2);
        const others = [...links.getLinksOf(inner)].map((link) => links.getLink(link).getOtherLeaf(inner));
        expectEq(others.length, 2);
        expectTrue(others.includes(tree.findLeaf(new Vector3Dd(-1, 0, 0))));
        expectTrue(others.includes(tree.findLeaf(new Vector3Dd(1, 0, 0))));
    });

    it("given_trianglesAtRandom_when_linked_then_theValidatorPasses", () => {
        for (let seed = 0; seed < 20; seed++) {
            const random = new Random(seed);
            const polygons = polygonsOf();
            for (let i = 0; i < 12; i++) {
                const numbers: number[] = [];
                for (let j = 0; j < 9; j++) {
                    // Some of them in one plane, one over other
                    numbers.push(i < 4 && j % 3 === 2 ? 0 : 2 * random.nextDouble() - 1);
                }
                polygons.add(polygon(...numbers));
            }
            linkValid(polygons);
        }
    });

    it("given_aLeafOfSeveralNodes_when_linked_then_isRefused", () => {
        const box = new AxisAlignedBoundingBox(new Vector3Dd(-2, -2, -2), new Vector3Dd(2, 2, 2));
        const tree = new BinarySpacePartitionTree();
        tree.addPlane(new InfinitePlane(1, 0, 0, 0));
        tree.addPlane(new InfinitePlane(0, 1, 0, 0));
        tree.addNode(0, BinarySpacePartitionElement.ofNode(1), BinarySpacePartitionElement.ofLeaf(0), box);
        tree.addNode(1, BinarySpacePartitionElement.ofLeaf(1), BinarySpacePartitionElement.ofLeaf(0), box);
        tree.addLeaf(box);
        tree.addLeaf(box);
        tree.finish();

        expectThrow(IllegalArgumentException, () => BinarySpacePartitionLinks.ofTree(tree, TOLERANCE));
        expectThrow(IllegalArgumentException, () =>
            BinarySpacePartitionLinks.ofSubdivision(divide(cube()), polygonsOf()),
        );
    });

    it("given_linksThatNoPolygonDivided_when_validated_then_hasProblems", () => {
        const polygons = polygonsOf(rectangle(-1, -1, 1, 1));
        const subdivision = divide(polygons);

        const problems = BinarySpacePartitionLinkValidator.validate(
            subdivision,
            BinarySpacePartitionLinks.ofTree(subdivision.getTree(), TOLERANCE),
            polygons,
        );

        expectEq(problems.size(), 2);
        expectTrue(problems.get(0).includes("polygon 0"));
        expectTrue(problems.get(1).includes("polygon 0"));
    });
});
