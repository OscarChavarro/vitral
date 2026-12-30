import { describe, expect, it } from "vitest";
import { Vector2Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd";
import { PolygonTriangulation } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation";
import type { PolygonTriangulator } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator";
import { TriangulationConstraints } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints";
import { DelaunayTriangulator } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunay/DelaunayTriangulator";
import { EarClippingTriangulator } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/earClipping/EarClippingTriangulator";
import { MonotoneDecompositionTriangulator } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator";
import { Polygon2D } from "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D";
import { expectDoubleEq, expectNear } from "../../../../GTestAssertions.js";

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

function checkSquareWithHole(
    triangulator: PolygonTriangulator,
    isOuterClockwise: boolean,
    isHoleClockwise: boolean,
): void {
    const polygon = new Polygon2D();
    addSquare(polygon, 0.0, 4.0, isOuterClockwise);
    polygon.nextLoop();
    addSquare(polygon, 1.0, 3.0, isHoleClockwise);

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
        // Action / Assert
        checkSquareWithHole(new MonotoneDecompositionTriangulator(), false, true);

        checkSquareWithHole(new MonotoneDecompositionTriangulator(), false, false);

        checkSquareWithHole(new MonotoneDecompositionTriangulator(), true, true);

        checkSquareWithHole(new MonotoneDecompositionTriangulator(), true, false);
    });

    it("EarClippingCoversSquareWithHole", () => {
        // Action / Assert
        checkSquareWithHole(new EarClippingTriangulator(), false, true);

        checkSquareWithHole(new EarClippingTriangulator(), false, false);

        checkSquareWithHole(new EarClippingTriangulator(), true, true);

        checkSquareWithHole(new EarClippingTriangulator(), true, false);
    });

    it("MonotoneDecompositionOfEmptyPolygonHasNoTriangles", () => {
        // 1. Arrange
        const polygon = new Polygon2D();

        // Action
        const triangulation = new MonotoneDecompositionTriangulator().triangulate(polygon);

        // Assert
        expect(triangulation.getVertexCount()).toBe(0);
        expect(triangulation.getTriangleCount()).toBe(0);
    });

    it("EarClippingOfEmptyPolygonHasNoTriangles", () => {
        // 1. Arrange
        const polygon = new Polygon2D();

        // Action
        const triangulation = new EarClippingTriangulator().triangulate(polygon);

        // Assert
        expect(triangulation.getVertexCount()).toBe(0);
        expect(triangulation.getTriangleCount()).toBe(0);
    });

    it("AddedVerticesFollowTheOnesOfThePolygon", () => {
        // 1. Arrange
        const polygon = new Polygon2D();

        // Action
        addSquare(polygon, 0.0, 2.0, false);
        const triangulation = new PolygonTriangulation(polygon);

        // Assert
        expect(triangulation.getTriangleCount()).toBe(0);

        // Action
        const vertexIndex = triangulation.addVertex(new Vector2Dd(1.0, 1.0));
        triangulation.addTriangle(0, 1, 4);
        const signedArea = triangulation.computeSignedArea(0);

        // Assert
        expect(vertexIndex).toBe(4);
        expect(triangulation.getInputVertexCount()).toBe(4);
        expect(triangulation.getVertexCount()).toBe(5);
        expect(triangulation.getTriangleVertexIndex(0, 2)).toBe(4);
        expectDoubleEq(1.0, signedArea);
    });

    it("ConstraintVerticesFollowTheOnesOfThePolygon", () => {
        // 1. Arrange
        const polygon = new Polygon2D();
        addSquare(polygon, 0.0, 4.0, false);
        const constraints = new TriangulationConstraints();
        const crossing = constraints.addSegment(-1.0, 2.0, 5.0, 2.0);
        const inside = constraints.addSegment(1.0, 1.0, 0.0, 0.0);
        const point = constraints.addPoint(3.0, 3.0);
        const outside = constraints.addPoint(9.0, 9.0);

        // Action
        const triangulation = new DelaunayTriangulator().triangulate(polygon, constraints);

        // Assert
        expect(triangulation.getInputVertexCount()).toBe(4);
        expect(triangulation.getConstraintVertexCount()).toBe(2);
        expect(triangulation.getSegmentVertexIndex(crossing, 0)).toBe(-1);
        expect(triangulation.getSegmentVertexIndex(crossing, 1)).toBe(-1);
        expect(triangulation.getSegmentVertexIndex(inside, 0)).toBe(4);
        expect(triangulation.getSegmentVertexIndex(inside, 1)).toBe(0);
        expect(triangulation.getPointVertexIndex(point)).toBe(5);
        expect(triangulation.getPointVertexIndex(outside)).toBe(-1);
        expect(triangulation.getVertexCount()).toBe(8);
    });
});
