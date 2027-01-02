import { describe, expect, it } from "vitest";
import { Polygon2D } from "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.js";
import { PolygonTopologicalMerger } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/PolygonTopologicalMerger.js";
import { Random } from "java/util/Random.js";

/**
Union of the contours of a polygon which share edges. The contours of the
operand are counterclockwise, and in the result the interior stays at the
left: its signed area is the area of the union.
*/
const EPSILON = 1e-9;

/** The new polygons have an empty contour, that the first one uses. */
function startContour(polygon: Polygon2D): void {
    if (polygon.getLoops()[polygon.getLoops().length - 1]!.getVertices().length > 0) {
        polygon.nextLoop();
    }
}

function addRectangle(polygon: Polygon2D, x0: number, y0: number, x1: number, y1: number): void {
    startContour(polygon);
    polygon.addVertex(x0, y0);
    polygon.addVertex(x1, y0);
    polygon.addVertex(x1, y1);
    polygon.addVertex(x0, y1);
}

function areaOf(polygon: Polygon2D): number {
    let area = 0;
    for (const contour of polygon.getLoops()) {
        const v = contour.getVertices();
        for (let j = 0; j < v.length; j++) {
            const a = v[j]!;
            const b = v[(j + 1) % v.length]!;
            area += (a.getX() * b.getY() - b.getX() * a.getY()) / 2;
        }
    }
    return area;
}

function lengthOf(polygon: Polygon2D): number {
    let length = 0;
    for (const contour of polygon.getLoops()) {
        const v = contour.getVertices();
        for (let j = 0; j < v.length; j++) {
            const a = v[j]!;
            const b = v[(j + 1) % v.length]!;
            length += Math.hypot(a.getX() - b.getX(), a.getY() - b.getY());
        }
    }
    return length;
}

function minimumX(polygon: Polygon2D, loop: number): number {
    return Math.min(
        ...polygon
            .getLoops()
            [loop]!.getVertices()
            .map((vertex) => vertex.getX()),
    );
}

describe("PolygonTopologicalMergerTest", () => {
    it("given_twoSquaresWithACommonEdge_when_merged_then_theEdgeIsRemoved", () => {
        // 1. Arrange
        const polygon = new Polygon2D();
        addRectangle(polygon, 0, 0, 1, 1);
        addRectangle(polygon, 1, 0, 2, 1);

        // Action
        new PolygonTopologicalMerger().mergeInPlace(polygon);

        // Assert
        expect(polygon.getLoops()).toHaveLength(1);
        expect(Math.abs(areaOf(polygon) - 2)).toBeLessThanOrEqual(EPSILON);
        expect(Math.abs(lengthOf(polygon) - 6)).toBeLessThanOrEqual(EPSILON);
    });

    /** The common line has a vertex of the upper squares in the middle of the lower edge. */
    it("given_edgesOfDifferentLength_when_merged_then_theyAreDividedAndRemoved", () => {
        // 1. Arrange
        const polygon = new Polygon2D();
        addRectangle(polygon, 0, 0, 2, 1);
        addRectangle(polygon, 0, 1, 1, 2);
        addRectangle(polygon, 1, 1, 2, 2);

        // Action
        new PolygonTopologicalMerger().mergeInPlace(polygon);

        // Assert
        expect(polygon.getLoops()).toHaveLength(1);
        expect(Math.abs(areaOf(polygon) - 4)).toBeLessThanOrEqual(EPSILON);
        expect(Math.abs(lengthOf(polygon) - 8)).toBeLessThanOrEqual(EPSILON);
    });

    /** Near the origin the contours are found by an index, and far from it one by one. */
    it.each([0, -3, 3.0e6])("given_repeatedContours_when_merged_then_onlyOneIsKept %s", (x: number) => {
        // 1. Arrange
        const polygon = new Polygon2D();
        addRectangle(polygon, x, 0, x + 1, 1);
        polygon.nextLoop();
        polygon.addVertex(x + 1, 1);
        polygon.addVertex(x, 1);
        polygon.addVertex(x, 0);
        polygon.addVertex(x + 1, 0);
        addRectangle(polygon, x + 5, 0, x + 6, 1);
        addRectangle(polygon, x, 0, x + 1, 1);

        // Action
        new PolygonTopologicalMerger().mergeInPlace(polygon);

        // Assert
        expect(polygon.getLoops()).toHaveLength(2);
        expect(Math.abs(lengthOf(polygon) - 8)).toBeLessThanOrEqual(1e-6);
        // The order of the contours is not given
        const first = minimumX(polygon, 0);
        const second = minimumX(polygon, 1);
        expect(Math.abs(Math.min(first, second) - x)).toBeLessThanOrEqual(1e-6);
        expect(Math.abs(Math.max(first, second) - (x + 5))).toBeLessThanOrEqual(1e-6);
    });

    /** The contours far from the origin are also compared with the ones near it. */
    it("given_contoursNearAndFarFromTheOrigin_when_merged_then_allAreCompared", () => {
        // 1. Arrange
        const polygon = new Polygon2D();
        for (const x of [3.0e6, 0, 3.0e6, 0, 7]) {
            addRectangle(polygon, x, 0, x + 1, 1);
        }

        // Action
        new PolygonTopologicalMerger().mergeInPlace(polygon);

        // Assert
        expect(polygon.getLoops()).toHaveLength(3);
        expect(Math.abs(lengthOf(polygon) - 12)).toBeLessThanOrEqual(1e-6);
    });

    it("given_oppositeContours_when_merged_then_nothingIsLeft", () => {
        // 1. Arrange
        const polygon = new Polygon2D();
        addRectangle(polygon, 0, 0, 1, 1);
        polygon.nextLoop();
        polygon.addVertex(0, 1);
        polygon.addVertex(1, 1);
        polygon.addVertex(1, 0);
        polygon.addVertex(0, 0);

        // Action
        new PolygonTopologicalMerger().mergeInPlace(polygon);

        // Assert
        expect(polygon.getLoops()).toHaveLength(1);
        expect(polygon.getLoops()[0]!.getVertices()).toHaveLength(0);
    });

    it("given_degeneratedContours_when_merged_then_theyAreCleanedOrRemoved", () => {
        // 1. Arrange
        const polygon = new Polygon2D();
        // A square with repeated vertices, vertices in the middle of its edges, and closed
        const square = [
            [0, 0],
            [1, 0],
            [2, 0],
            [2, 0],
            [2, 2],
            [1, 2],
            [0, 2],
            [0, 1],
            [0, 0],
        ];
        for (const p of square) {
            polygon.addVertex(p[0]!, p[1]!, 0.25, 0.5, 0.75);
        }
        // Two points, a line, and an empty contour
        polygon.nextLoop();
        polygon.addVertex(5, 5);
        polygon.addVertex(6, 6);
        polygon.nextLoop();
        polygon.addVertex(5, 5);
        polygon.addVertex(6, 6);
        polygon.addVertex(8, 8);
        polygon.nextLoop();

        // Action
        new PolygonTopologicalMerger().mergeInPlace(polygon);

        // Assert
        expect(polygon.getLoops()).toHaveLength(1);
        expect(polygon.getLoops()[0]!.getVertices()).toHaveLength(4);
        for (const v of polygon.getLoops()[0]!.getVertices()) {
            expect(v.getColor().r()).toBe(0.25);
            expect(v.getColor().g()).toBe(0.5);
            expect(v.getColor().b()).toBe(0.75);
        }
        expect(Math.abs(areaOf(polygon) - 4)).toBeLessThanOrEqual(EPSILON);
    });

    it("given_noContours_when_merged_then_thereIsAnEmptyOne", () => {
        // 1. Arrange
        const polygon = new Polygon2D();

        // Action
        new PolygonTopologicalMerger().mergeInPlace(polygon);
        new PolygonTopologicalMerger().mergeInPlace(null);

        // Assert
        expect(polygon.getLoops()).toHaveLength(1);
        expect(polygon.getLoops()[0]!.getVertices()).toHaveLength(0);
    });

    it("given_aGapSmallerThanTheTolerance_when_merged_then_itIsClosed", () => {
        // 1. Arrange
        const polygon = new Polygon2D();
        const separated = new Polygon2D();
        addRectangle(polygon, 0, 0, 1, 1);
        addRectangle(polygon, 1.004, 0, 2, 1);
        addRectangle(separated, 0, 0, 1, 1);
        addRectangle(separated, 1.004, 0, 2, 1);

        // Action
        new PolygonTopologicalMerger().mergeInPlace(polygon, 0.01);
        new PolygonTopologicalMerger().mergeInPlace(separated);

        // Assert
        expect(polygon.getLoops()).toHaveLength(1);
        expect(Math.abs(areaOf(polygon) - 2)).toBeLessThanOrEqual(0.01);
        expect(separated.getLoops()).toHaveLength(2);
        expect(Math.abs(areaOf(separated) - 1.996)).toBeLessThanOrEqual(EPSILON);
    });

    /**
    Some cells of a grid, each one divided in two triangles, in any order: the
    boundary has the sides between a cell of the set and one which is not in it.
    */
    it("given_randomCellsOfAGrid_when_merged_then_onlyTheirBoundaryIsLeft", () => {
        for (let example = 0; example < 50; example++) {
            // 1. Arrange
            const random = new Random(example);
            const n = 6;
            const cells: boolean[][] = Array.from({ length: n + 2 }, () => new Array<boolean>(n + 2).fill(false));
            let numberOfCells = 0;
            const triangles: number[][] = [];
            for (let i = 1; i <= n; i++) {
                for (let j = 1; j <= n; j++) {
                    cells[i]![j] = example === 0 || random.nextInt(3) > 0;
                    if (cells[i]![j]) {
                        numberOfCells++;
                        triangles.splice(random.nextInt(triangles.length + 1), 0, [i, j, 0]);
                        triangles.splice(random.nextInt(triangles.length + 1), 0, [i, j, 1]);
                    }
                }
            }
            let sides = 0;
            for (let i = 0; i <= n; i++) {
                for (let j = 0; j <= n; j++) {
                    sides += (cells[i]![j] !== cells[i + 1]![j] ? 1 : 0) + (cells[i]![j] !== cells[i]![j + 1] ? 1 : 0);
                }
            }
            const polygon = new Polygon2D();
            for (const t of triangles) {
                startContour(polygon);
                polygon.addVertex(t[0]!, t[1]!);
                polygon.addVertex(t[0]! + 1, t[1]! + t[2]!);
                polygon.addVertex(t[0]! + 1 - t[2]!, t[1]! + 1);
            }

            // Action
            new PolygonTopologicalMerger().mergeInPlace(polygon);

            // Assert
            expect(Math.abs(areaOf(polygon) - numberOfCells), `example ${example}`).toBeLessThanOrEqual(EPSILON);
            expect(Math.abs(lengthOf(polygon) - sides), `example ${example}`).toBeLessThanOrEqual(EPSILON);
        }
    });
});
