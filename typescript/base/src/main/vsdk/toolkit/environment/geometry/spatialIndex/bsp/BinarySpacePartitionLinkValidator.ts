import { Double } from "../../../../../../java/lang/Double.js";
import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import { String as JavaString } from "../../../../../../java/lang/String.js";
import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import type { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { BinarySpacePartitionCell } from "./BinarySpacePartitionCell.js";
import { BinarySpacePartitionElement } from "./BinarySpacePartitionElement.js";
import type { BinarySpacePartitionLinks } from "./BinarySpacePartitionLinks.js";
import type { BinarySpacePartitionSubdivision } from "./BinarySpacePartitionSubdivision.js";
import { _ConvexPolygon } from "./_ConvexPolygon.js";

/**
Checks the links of a `BinarySpacePartitionSubdivision`: each one is in the
plane of its node and on a wall of its two cells, the ones of a cell cover
its walls, except the sides of the domain, the ones of a polygon have its
area, and no link is covered only in part.
It is slow, for the tests and for who doubts.
Stateless.
*/
export class BinarySpacePartitionLinkValidator {
    /** Part of an area that the tolerance can hide */
    private static readonly FRACTION = 1.0e-4;
    /** Problems of one kind that are told one by one */
    private static readonly LARGEST_COUNT = 5;

    private constructor() {}

    /**
    @param polygons the ones that divided the links
    @return what is wrong, in words; empty when nothing is
    */
    /// BORROW: `polygons`: valid during the call.
    public static validate(
        subdivision: BinarySpacePartitionSubdivision,
        links: BinarySpacePartitionLinks,
        polygons: ArrayList<ArrayList<Vector3Dd>>,
    ): ArrayList<string> {
        const problems = new ArrayList<string>();
        const cells = new ArrayList<BinarySpacePartitionCell>();
        for (let i = 0; i < subdivision.getTree().getLeafCount(); i++) {
            cells.add(subdivision.makeCell(i));
        }
        BinarySpacePartitionLinkValidator.checkPlaces(subdivision, links, cells, problems);
        BinarySpacePartitionLinkValidator.checkWalls(subdivision, links, cells, problems);
        BinarySpacePartitionLinkValidator.checkAreas(subdivision, links, polygons, problems);
        BinarySpacePartitionLinkValidator.checkCovers(subdivision, links, polygons, problems);
        return problems;
    }

    private static checkPlaces(
        subdivision: BinarySpacePartitionSubdivision,
        links: BinarySpacePartitionLinks,
        cells: ArrayList<BinarySpacePartitionCell>,
        problems: ArrayList<string>,
    ): void {
        const allowed = 4 * subdivision.getTolerance();
        let count = 0;
        for (let i = 0; i < links.getLinkCount(); i++) {
            const link = links.getLink(i);
            const plane = subdivision.getTree().getPlaneOf(BinarySpacePartitionElement.ofNode(link.getNodeIndex()));
            let isWrong =
                link.getLeaf(0) === link.getLeaf(1) ||
                !(_ConvexPolygon.areaVectorOf(link.getCorners()).dotProduct(plane.getCoefficients()) > 0);
            for (let j = 0; j < link.getCorners().size(); j++) {
                const corner = link.getCorners().get(j);
                isWrong = isWrong || JavaMath.abs(plane.pointDistance(corner)) > allowed;
                for (let side = 0; side < 2; side++) {
                    isWrong =
                        isWrong ||
                        BinarySpacePartitionLinkValidator.isOut(corner, cells.get(link.getLeaf(side)), allowed);
                }
            }
            if (isWrong && count++ < BinarySpacePartitionLinkValidator.LARGEST_COUNT) {
                problems.add(
                    JavaString.format(
                        "The link %d is not between the cells %d and %d",
                        i,
                        link.getLeaf(0),
                        link.getLeaf(1),
                    ).toString(),
                );
            }
        }
    }

    private static isOut(point: Vector3Dd, cell: BinarySpacePartitionCell, allowed: number): boolean {
        for (let i = 0; i < cell.getWallCount(); i++) {
            if (point.subtract(cell.getWallPolygon(i).get(0)).dotProduct(cell.getWallNormal(i)) > allowed) {
                return true;
            }
        }
        return false;
    }

    private static checkWalls(
        subdivision: BinarySpacePartitionSubdivision,
        links: BinarySpacePartitionLinks,
        cells: ArrayList<BinarySpacePartitionCell>,
        problems: ArrayList<string>,
    ): void {
        let count = 0;
        for (let i = 0; i < cells.size(); i++) {
            let expected = 0;
            let length = 0;
            for (let j = 0; j < cells.get(i).getWallCount(); j++) {
                if (cells.get(i).getWallPlaneIndex(j) !== BinarySpacePartitionCell.NO_PLANE) {
                    expected += _ConvexPolygon.areaOf(cells.get(i).getWallPolygon(j));
                    length += _ConvexPolygon.perimeterOf(cells.get(i).getWallPolygon(j));
                }
            }
            let area = 0;
            for (let j = 0; j < links.getLinksOf(i).size(); j++) {
                const corners = links.getLink(links.getLinksOf(i).get(j)).getCorners();
                area += _ConvexPolygon.areaOf(corners);
                length += _ConvexPolygon.perimeterOf(corners);
            }
            const allowed =
                BinarySpacePartitionLinkValidator.FRACTION * expected + 4 * subdivision.getTolerance() * length;
            if (JavaMath.abs(area - expected) > allowed && count++ < BinarySpacePartitionLinkValidator.LARGEST_COUNT) {
                problems.add(
                    JavaString.format(
                        "The walls of the cell %d have an area of %.6f, and its links of %.6f",
                        i,
                        expected,
                        area,
                    ).toString(),
                );
            }
        }
    }

    private static checkAreas(
        subdivision: BinarySpacePartitionSubdivision,
        links: BinarySpacePartitionLinks,
        polygons: ArrayList<ArrayList<Vector3Dd>>,
        problems: ArrayList<string>,
    ): void {
        const areas: number[] = new Array<number>(polygons.size()).fill(0);
        const lengths: number[] = new Array<number>(polygons.size()).fill(0);
        for (let i = 0; i < links.getLinkCount(); i++) {
            const link = links.getLink(i);
            for (let j = 0; j < link.getPolygons().size(); j++) {
                areas[link.getPolygons().get(j)]! += _ConvexPolygon.areaOf(link.getCorners());
                lengths[link.getPolygons().get(j)]! += _ConvexPolygon.perimeterOf(link.getCorners());
            }
        }
        let count = 0;
        for (let i = 0; i < polygons.size(); i++) {
            const expected = _ConvexPolygon.areaOf(polygons.get(i));
            const allowed =
                BinarySpacePartitionLinkValidator.FRACTION * expected +
                4 * subdivision.getTolerance() * (lengths[i]! + _ConvexPolygon.perimeterOf(polygons.get(i)));
            if (
                JavaMath.abs(areas[i]! - expected) > allowed &&
                count++ < BinarySpacePartitionLinkValidator.LARGEST_COUNT
            ) {
                problems.add(
                    JavaString.format(
                        "The polygon %d has an area of %.6f, and its links of %.6f",
                        i,
                        expected,
                        areas[i]!,
                    ).toString(),
                );
            }
        }
    }

    /** The middle of a link is in the polygons that it says, and in no other */
    private static checkCovers(
        subdivision: BinarySpacePartitionSubdivision,
        links: BinarySpacePartitionLinks,
        polygons: ArrayList<ArrayList<Vector3Dd>>,
        problems: ArrayList<string>,
    ): void {
        const tree = subdivision.getTree();
        let count = 0;
        for (let i = 0; i < links.getLinkCount(); i++) {
            const link = links.getLink(i);
            const planeIndex = tree.getPlaneIndexOf(BinarySpacePartitionElement.ofNode(link.getNodeIndex()));
            const normal = tree.getPlane(planeIndex).getCoefficients().normalized();
            const middle = _ConvexPolygon.middleOf(link.getCorners());
            for (let j = 0; j < polygons.size(); j++) {
                const depth =
                    subdivision.getPlaneIndexOf(j) !== planeIndex
                        ? -Double.MAX_VALUE
                        : BinarySpacePartitionLinkValidator.depthOf(middle, polygons.get(j), normal);
                const isWrong = link.getPolygons().contains(j)
                    ? depth < -4 * subdivision.getTolerance()
                    : depth > 4 * subdivision.getTolerance();
                if (isWrong && count++ < BinarySpacePartitionLinkValidator.LARGEST_COUNT) {
                    problems.add(JavaString.format("The polygon %d covers the link %d only in part", j, i).toString());
                }
            }
        }
    }

    /** How far a point of its plane is from the nearest edge, negative when it is out of the polygon */
    private static depthOf(point: Vector3Dd, polygon: ArrayList<Vector3Dd>, normal: Vector3Dd): number {
        let depth = Double.MAX_VALUE;
        for (let i = 0; i < polygon.size(); i++) {
            const out = _ConvexPolygon.edgeNormalOf(polygon, i, normal);
            depth = JavaMath.min(depth, polygon.get(i).subtract(point).dotProduct(out));
        }
        return depth;
    }
}
