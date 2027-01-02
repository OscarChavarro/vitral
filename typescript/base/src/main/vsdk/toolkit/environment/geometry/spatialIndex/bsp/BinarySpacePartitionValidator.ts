import { Double } from "../../../../../../java/lang/Double.js";
import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import { String as JavaString } from "../../../../../../java/lang/String.js";
import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import { Random } from "../../../../../../java/util/Random.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { AxisAlignedBoundingBox } from "../../boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { ReentrantPolygonClipper } from "../../geometricProcessing/polygonClippers/convexPolygonClipper/ReentrantPolygonClipper.js";
import type { InfinitePlane } from "../../surface/InfinitePlane.js";
import type { BinarySpacePartitionCell } from "./BinarySpacePartitionCell.js";
import type { BinarySpacePartitionSubdivision } from "./BinarySpacePartitionSubdivision.js";

/**
Checks a `BinarySpacePartitionSubdivision` against the polygons that it was made
from: its cells are convex and fill the domain without being one over the other,
no polygon crosses the inside of a cell, each polygon has its whole area in the
walls of the cells at its two sides, and the tree finds the cell of a point.
It is slow, for the tests and for who doubts.
Stateless.
*/
export class BinarySpacePartitionValidator {
    /** Part of a volume or of an area that the tolerance can hide */
    private static readonly FRACTION = 1.0e-4;
    private static readonly POINTS = 2000;
    /** Problems of one kind that are told one by one */
    private static readonly LARGEST_COUNT = 5;

    private constructor() {}

    /**
    @param polygons the ones that the builder received
    @return what is wrong, in words; empty when nothing is
    */
    /// BORROW: `polygons`: valid during the call.
    public static validate(
        subdivision: BinarySpacePartitionSubdivision,
        polygons: ArrayList<ArrayList<Vector3Dd>>,
    ): ArrayList<string> {
        const problems = new ArrayList<string>();
        const cells = new ArrayList<BinarySpacePartitionCell>();
        for (let i = 0; i < subdivision.getTree().getLeafCount(); i++) {
            cells.add(subdivision.makeCell(i));
        }
        BinarySpacePartitionValidator.checkCells(subdivision, cells, problems);
        BinarySpacePartitionValidator.checkPolygons(subdivision, cells, polygons, problems);
        BinarySpacePartitionValidator.checkPoints(subdivision, cells, problems);
        return problems;
    }

    private static checkCells(
        subdivision: BinarySpacePartitionSubdivision,
        cells: ArrayList<BinarySpacePartitionCell>,
        problems: ArrayList<string>,
    ): void {
        const tolerance = subdivision.getTolerance();
        const domain = subdivision.getTree().getBounds(subdivision.getTree().getRoot());
        let volume = 0;
        let count = 0;
        for (let i = 0; i < cells.size(); i++) {
            volume += cells.get(i).getVolume();
            const isWrong =
                cells.get(i).isEmpty() ||
                !(cells.get(i).getVolume() > 0) ||
                !BinarySpacePartitionValidator.isConvex(cells.get(i), 4 * tolerance);
            if (isWrong && count++ < BinarySpacePartitionValidator.LARGEST_COUNT) {
                problems.add(JavaString.format("The cell %d is empty or not convex", i).toString());
            }
        }
        const expected = domain.extent(0) * domain.extent(1) * domain.extent(2);
        if (JavaMath.abs(volume - expected) > BinarySpacePartitionValidator.FRACTION * expected) {
            problems.add(
                JavaString.format(
                    "The cells have a volume of %.6f, and the domain of %.6f",
                    volume,
                    expected,
                ).toString(),
            );
        }
    }

    private static isConvex(cell: BinarySpacePartitionCell, tolerance: number): boolean {
        for (let i = 0; i < cell.getWallCount(); i++) {
            const normal = cell.getWallNormal(i);
            const distance = cell.getWallPolygon(i).get(0).dotProduct(normal);
            for (let j = 0; j < cell.getWallCount(); j++) {
                for (let k = 0; k < cell.getWallPolygon(j).size(); k++) {
                    if (cell.getWallPolygon(j).get(k).dotProduct(normal) > distance + tolerance) {
                        return false;
                    }
                }
            }
        }
        return true;
    }

    private static checkPolygons(
        subdivision: BinarySpacePartitionSubdivision,
        cells: ArrayList<BinarySpacePartitionCell>,
        polygons: ArrayList<ArrayList<Vector3Dd>>,
        problems: ArrayList<string>,
    ): void {
        const tolerance = subdivision.getTolerance();
        let crossings = 0;
        let uncovered = 0;
        for (let i = 0; i < polygons.size(); i++) {
            const plane = subdivision.getTree().getPlane(subdivision.getPlaneIndexOf(i));
            const areas: number[] = [0, 0];
            for (let j = 0; j < cells.size(); j++) {
                if (BinarySpacePartitionValidator.areApart(polygons.get(i), cells.get(j).getBounds(), tolerance)) {
                    continue;
                }
                const part = BinarySpacePartitionValidator.clip(polygons.get(i), cells.get(j), tolerance);
                if (part.isEmpty()) {
                    continue;
                }
                const heights = BinarySpacePartitionValidator.heightsOf(cells.get(j), plane);
                if (heights[0]! < -4 * tolerance && heights[1]! > 4 * tolerance) {
                    if (crossings++ < BinarySpacePartitionValidator.LARGEST_COUNT) {
                        problems.add(JavaString.format("The polygon %d crosses the cell %d", i, j).toString());
                    }
                    continue;
                }
                areas[heights[1]! > -heights[0]! ? 0 : 1]! += BinarySpacePartitionValidator.areaOf(part);
                if (
                    !subdivision.getPolygonsOf(j).contains(i) &&
                    BinarySpacePartitionValidator.areaOf(part) > tolerance
                ) {
                    problems.add(JavaString.format("The cell %d does not have the polygon %d", j, i).toString());
                }
            }
            const expected = BinarySpacePartitionValidator.areaOf(polygons.get(i));
            const allowed =
                BinarySpacePartitionValidator.FRACTION * expected +
                4 * tolerance * BinarySpacePartitionValidator.perimeterOf(polygons.get(i));
            for (let side = 0; side < 2; side++) {
                if (
                    JavaMath.abs(areas[side]! - expected) > allowed &&
                    uncovered++ < BinarySpacePartitionValidator.LARGEST_COUNT
                ) {
                    problems.add(
                        JavaString.format(
                            "The polygon %d has an area of %.6f, and %.6f in the cells at its %s",
                            i,
                            expected,
                            areas[side]!,
                            side === 0 ? "front" : "back",
                        ).toString(),
                    );
                }
            }
        }
    }

    private static areApart(polygon: ArrayList<Vector3Dd>, box: AxisAlignedBoundingBox, tolerance: number): boolean {
        for (let axis = 0; axis < 3; axis++) {
            let low = Double.MAX_VALUE;
            let high = -Double.MAX_VALUE;
            for (let i = 0; i < polygon.size(); i++) {
                low = JavaMath.min(low, polygon.get(i).component(axis));
                high = JavaMath.max(high, polygon.get(i).component(axis));
            }
            if (high < box.getMin().component(axis) - tolerance || low > box.getMax().component(axis) + tolerance) {
                return true;
            }
        }
        return false;
    }

    private static clip(
        polygon: ArrayList<Vector3Dd>,
        cell: BinarySpacePartitionCell,
        tolerance: number,
    ): ArrayList<Vector3Dd> {
        let part = polygon;
        for (let i = 0; i < cell.getWallCount() && !part.isEmpty(); i++) {
            const normal = cell.getWallNormal(i);
            part = ReentrantPolygonClipper.clipToHalfSpace(
                part,
                normal,
                cell.getWallPolygon(i).get(0).dotProduct(normal),
                tolerance,
            );
        }
        return part;
    }

    /** The lowest and the highest place of a cell over a plane */
    private static heightsOf(cell: BinarySpacePartitionCell, plane: InfinitePlane): number[] {
        const heights: number[] = [Double.MAX_VALUE, -Double.MAX_VALUE];
        for (let i = 0; i < cell.getWallCount(); i++) {
            for (let k = 0; k < cell.getWallPolygon(i).size(); k++) {
                const height = plane.pointDistance(cell.getWallPolygon(i).get(k));
                heights[0] = JavaMath.min(heights[0]!, height);
                heights[1] = JavaMath.max(heights[1]!, height);
            }
        }
        return heights;
    }

    private static areaOf(polygon: ArrayList<Vector3Dd>): number {
        let sum = new Vector3Dd();
        for (let i = 2; i < polygon.size(); i++) {
            const first = polygon.get(i - 1).subtract(polygon.get(0));
            sum = sum.add(first.crossProduct(polygon.get(i).subtract(polygon.get(0))));
        }
        return sum.length() / 2;
    }

    private static perimeterOf(polygon: ArrayList<Vector3Dd>): number {
        let length = 0;
        for (let i = 0; i < polygon.size(); i++) {
            length += polygon.get(i).distance(polygon.get((i + 1) % polygon.size()));
        }
        return length;
    }

    /** The tree and a search in all the cells find the same one. A point near a wall can be of its two cells */
    private static checkPoints(
        subdivision: BinarySpacePartitionSubdivision,
        cells: ArrayList<BinarySpacePartitionCell>,
        problems: ArrayList<string>,
    ): void {
        const domain = subdivision.getTree().getBounds(subdivision.getTree().getRoot());
        const random = new Random(1);
        let count = 0;
        for (let i = 0; i < BinarySpacePartitionValidator.POINTS; i++) {
            const point = new Vector3Dd(
                domain.getMin().x() + random.nextDouble() * domain.extent(0),
                domain.getMin().y() + random.nextDouble() * domain.extent(1),
                domain.getMin().z() + random.nextDouble() * domain.extent(2),
            );
            const found = subdivision.getTree().findLeaf(point);
            for (let j = 0; j < cells.size(); j++) {
                const depth = BinarySpacePartitionValidator.depthOf(point, cells.get(j));
                const isWrong =
                    j === found ? depth < -4 * subdivision.getTolerance() : depth > 4 * subdivision.getTolerance();
                if (isWrong && count++ < BinarySpacePartitionValidator.LARGEST_COUNT) {
                    problems.add(
                        JavaString.format(
                            "The point (%.4f, %.4f, %.4f) is of the cell %d, and not of the %d",
                            point.x(),
                            point.y(),
                            point.z(),
                            j === found ? -1 : j,
                            found,
                        ).toString(),
                    );
                }
            }
        }
    }

    /** How far a point is from the nearest wall, negative when it is out of the cell */
    private static depthOf(point: Vector3Dd, cell: BinarySpacePartitionCell): number {
        let depth = Double.MAX_VALUE;
        for (let i = 0; i < cell.getWallCount(); i++) {
            const normal = cell.getWallNormal(i);
            depth = JavaMath.min(depth, cell.getWallPolygon(i).get(0).subtract(point).dotProduct(normal));
        }
        return depth;
    }
}
