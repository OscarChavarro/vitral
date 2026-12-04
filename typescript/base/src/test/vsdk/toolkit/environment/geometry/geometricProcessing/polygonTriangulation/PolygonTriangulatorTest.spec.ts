import { describe, expect, it } from "vitest";
import { Vector2Dd } from "vsdk/toolkit/common/linealAlgebra/Vector2Dd";
import { PolygonTriangulation } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation";
import type { PolygonTriangulator } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator";
import { MonotoneDecompositionTriangulator } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator";
import { Polygon2D } from "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D";
import { expectDoubleEq, expectNear } from "../../../../../../GTestAssertions.js";

function addSquare(polygon: Polygon2D, minimum: number, maximum: number, isClockwise: boolean): void {
    polygon.addVertex(minimum, minimum);
    if (isClockwise) {
        polygon.addVertex(minimum, maximum);
        polygon.addVertex(maximum, maximum);
        polygon.addVertex(maximum, minimum);
    } else {
        polygon.addVertex(maximum, minimum);
        polygon.addVertex(maximum, maximum);
        polygon.addVertex(minimum, maximum);
    }
}

function checkSquareWithHole(isOuterClockwise: boolean, isHoleClockwise: boolean): void {
    const polygon = new Polygon2D();
    addSquare(polygon, 0.0, 4.0, isOuterClockwise);
    polygon.nextLoop();
    addSquare(polygon, 1.0, 3.0, isHoleClockwise);

    const triangulator: PolygonTriangulator = new MonotoneDecompositionTriangulator();
    const triangulation = triangulator.triangulate(polygon);

    expect(triangulation.getInputVertexCount()).toBe(8);
    expect(triangulation.getVertexCount()).toBe(8);
    expect(triangulation.getTriangleCount()).toBe(8);
    expect(triangulation.getVertex(4).equals(new Vector2Dd(1.0, 1.0))).toBe(true);
    let area = 0.0;
    for (let i = 0; i < triangulation.getTriangleCount(); ++i) {
        expect(triangulation.computeSignedArea(i)).toBeGreaterThan(0.0);
        area += triangulation.computeSignedArea(i);
    }
    expectNear(12.0, area, 1e-12);
}

describe("PolygonTriangulatorTest", () => {
    it("MonotoneDecompositionCoversSquareWithHole", () => {
        checkSquareWithHole(false, true);
        checkSquareWithHole(false, false);
        checkSquareWithHole(true, true);
        checkSquareWithHole(true, false);
    });

    it("MonotoneDecompositionOfEmptyPolygonHasNoTriangles", () => {
        const polygon = new Polygon2D();
        const triangulation = new MonotoneDecompositionTriangulator().triangulate(polygon);
        expect(triangulation.getVertexCount()).toBe(0);
        expect(triangulation.getTriangleCount()).toBe(0);
    });

    it("AddedVerticesFollowTheOnesOfThePolygon", () => {
        const polygon = new Polygon2D();
        addSquare(polygon, 0.0, 2.0, false);
        const triangulation = new PolygonTriangulation(polygon);
        expect(triangulation.getTriangleCount()).toBe(0);
        expect(triangulation.addVertex(new Vector2Dd(1.0, 1.0))).toBe(4);
        triangulation.addTriangle(0, 1, 4);
        expect(triangulation.getInputVertexCount()).toBe(4);
        expect(triangulation.getVertexCount()).toBe(5);
        expect(triangulation.getTriangleVertexIndex(0, 2)).toBe(4);
        expectDoubleEq(1.0, triangulation.computeSignedArea(0));
    });
});
