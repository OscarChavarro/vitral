import { describe, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { PlanarPolygonClipper } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/planarPolygonClipper/PlanarPolygonClipper.js";
import { Polygon2D } from "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.js";
import { Vector2Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.js";
import { Vertex2D } from "vsdk/toolkit/environment/geometry/element/Vertex2D.js";
import {
    expectDoubleEq,
    expectEq,
    expectFalse,
    expectGt,
    expectNear,
    expectTrue,
} from "../../../../../GTestAssertions.js";

/**
The polygon and segment clipping of the discontinuity meshing, checked with
areas and points computed by hand on squares and triangles.
*/
const TOLERANCE = 1.0e-9;

/** The rectangle of two opposite corners, counterclockwise */
function rectangle(x0: number, y0: number, x1: number, y1: number): Vector2Dd[] {
    const result: Vector2Dd[] = [];
    result.push(new Vector2Dd(x0, y0));
    result.push(new Vector2Dd(x1, y0));
    result.push(new Vector2Dd(x1, y1));
    result.push(new Vector2Dd(x0, y1));
    return result;
}

/** Adds the rectangle as one more loop of the polygon */
function addRectangle(polygon: Polygon2D, x0: number, y0: number, x1: number, y1: number): void {
    if (PlanarPolygonClipper.hasArea(polygon)) {
        polygon.nextLoop();
    }
    PlanarPolygonClipper.setPolygon(rectangle(x0, y0, x1, y1), polygon);
}

describe("PlanarPolygonClipperTest", () => {
    it("signedAreaIsPositiveCounterclockwiseAndNegativeClockwise", () => {
        // Arrange
        const polygon = rectangle(1, 1, 4, 3);
        const reversed: Vector2Dd[] = [];
        for (let i = 3; i >= 0; i--) {
            reversed.push(polygon[i]!);
        }

        // Act / Assert: twice the area 3 x 2
        expectDoubleEq(12.0, PlanarPolygonClipper.doubleSignedArea(polygon));
        expectDoubleEq(-12.0, PlanarPolygonClipper.doubleSignedArea(reversed));
    });

    it("makeCounterClockwiseReversesOnlyClockwisePolygons", () => {
        // Arrange
        const polygon = rectangle(0, 0, 2, 1);
        const clockwise: Vector2Dd[] = [];
        clockwise.push(new Vector2Dd(0, 0));
        clockwise.push(new Vector2Dd(0, 1));
        clockwise.push(new Vector2Dd(2, 0));

        // Act
        PlanarPolygonClipper.makeCounterClockwise(polygon);
        PlanarPolygonClipper.makeCounterClockwise(clockwise);

        // Assert
        expectDoubleEq(2.0, polygon[1]!.x());
        expectDoubleEq(2.0, PlanarPolygonClipper.doubleSignedArea(clockwise));
        expectDoubleEq(2.0, clockwise[0]!.x());
    });

    it("clipSegmentToConvexKeepsThePartInside", () => {
        // Arrange: a horizontal segment that crosses the unit square
        const square = rectangle(0, 0, 1, 1);
        const a = new Vector2Dd(-1, 0.25);
        const b = new Vector2Dd(3, 0.25);

        // Act
        const kept = PlanarPolygonClipper.clipSegmentToConvex(square, a, b, 0.0);

        // Assert
        expectTrue(kept);
        expectNear(0.0, a.x(), TOLERANCE);
        expectNear(1.0, b.x(), TOLERANCE);
        expectNear(0.25, a.y(), TOLERANCE);
        expectNear(0.25, b.y(), TOLERANCE);
    });

    it("clipSegmentToConvexRejectsSegmentsOutside", () => {
        // Arrange: one parallel to an edge, and one that passes by a corner
        const square = rectangle(0, 0, 1, 1);
        const a = new Vector2Dd(-1, 1.5);
        const b = new Vector2Dd(3, 1.5);
        const c = new Vector2Dd(1.5, 0);
        const d = new Vector2Dd(0.9, 2);

        // Act / Assert
        expectFalse(PlanarPolygonClipper.clipSegmentToConvex(square, a, b, 0.0));
        expectFalse(PlanarPolygonClipper.clipSegmentToConvex(square, c, d, 0.0));
    });

    it("clipSegmentToConvexIgnoresRepeatedVerticesAndWidensByTheTolerance", () => {
        // Arrange: the first vertex of the square is there twice
        const square: Vector2Dd[] = [];
        square.push(new Vector2Dd(0, 0));
        square.push(new Vector2Dd(0, 0));
        square.push(new Vector2Dd(1, 0));
        square.push(new Vector2Dd(1, 1));
        square.push(new Vector2Dd(0, 1));
        const a = new Vector2Dd(0.5, -1);
        const b = new Vector2Dd(0.5, 2);

        // Act
        const kept = PlanarPolygonClipper.clipSegmentToConvex(square, a, b, 0.125);

        // Assert
        expectTrue(kept);
        expectNear(-0.125, a.y(), TOLERANCE);
        expectNear(1.125, b.y(), TOLERANCE);
    });

    it("clipToConvexGivesTheIntersection", () => {
        // Arrange: overlap [0.5, 1] x [0.5, 1]
        const clipped: Vector2Dd[] = [];

        // Act
        PlanarPolygonClipper.clipToConvex(rectangle(0.5, 0.5, 2, 2), rectangle(0, 0, 1, 1), clipped);

        // Assert
        expectNear(0.5, PlanarPolygonClipper.doubleSignedArea(clipped), TOLERANCE);
        for (let i = 0; i < clipped.length; i++) {
            expectTrue(clipped[i]!.x() >= 0.5 - TOLERANCE && clipped[i]!.x() <= 1.0 + TOLERANCE);
            expectTrue(clipped[i]!.y() >= 0.5 - TOLERANCE && clipped[i]!.y() <= 1.0 + TOLERANCE);
        }
    });

    it("clipToConvexOfTheTwoSidesOfALineAddsUpToTheWhole", () => {
        // Arrange: the two halves of [0, 4] x [0, 4] beside the line x = 1.3
        const triangle: Vector2Dd[] = [];
        triangle.push(new Vector2Dd(0.2, 0.1));
        triangle.push(new Vector2Dd(3.7, 0.9));
        triangle.push(new Vector2Dd(1.1, 3.2));
        const left: Vector2Dd[] = [];
        const right: Vector2Dd[] = [];

        // Act
        PlanarPolygonClipper.clipToConvex(triangle, rectangle(0, 0, 1.3, 4), left);
        PlanarPolygonClipper.clipToConvex(triangle, rectangle(1.3, 0, 4, 4), right);

        // Assert
        expectGt(PlanarPolygonClipper.doubleSignedArea(left), 0.0);
        expectGt(PlanarPolygonClipper.doubleSignedArea(right), 0.0);
        expectNear(
            PlanarPolygonClipper.doubleSignedArea(triangle),
            PlanarPolygonClipper.doubleSignedArea(left) + PlanarPolygonClipper.doubleSignedArea(right),
            TOLERANCE,
        );
    });

    it("clipToConvexOfDisjointPolygonsIsEmpty", () => {
        // Arrange
        const clipped: Vector2Dd[] = [];
        clipped.push(new Vector2Dd(7, 7));

        // Act
        PlanarPolygonClipper.clipToConvex(rectangle(3, 3, 4, 4), rectangle(0, 0, 1, 1), clipped);

        // Assert
        expectEq(0, clipped.length);
    });

    it("liesOnConvexBoundaryNeedsBothEndsOnOneEdge", () => {
        // Arrange
        const square = rectangle(0, 0, 1, 1);

        // Act / Assert
        expectTrue(
            PlanarPolygonClipper.liesOnConvexBoundary(square, new Vector2Dd(1, 0.2), new Vector2Dd(1, 0.7), TOLERANCE),
        );
        expectFalse(
            PlanarPolygonClipper.liesOnConvexBoundary(square, new Vector2Dd(1, 0.2), new Vector2Dd(0.5, 1), TOLERANCE),
        );
    });

    it("classifyPointWithAHole", () => {
        // Arrange: a square of side 4 with a square hole of side 2, and a loop without area
        const polygon = new Polygon2D();
        addRectangle(polygon, 0, 0, 4, 4);
        addRectangle(polygon, 1, 1, 3, 3);
        polygon.nextLoop();
        polygon.addVertex(9, 9);

        // Act / Assert
        expectEq(1, PlanarPolygonClipper.classifyPoint(polygon, new Vector2Dd(0.5, 2), TOLERANCE));
        expectEq(-1, PlanarPolygonClipper.classifyPoint(polygon, new Vector2Dd(2, 2), TOLERANCE));
        expectEq(-1, PlanarPolygonClipper.classifyPoint(polygon, new Vector2Dd(5, 2), TOLERANCE));
        expectEq(0, PlanarPolygonClipper.classifyPoint(polygon, new Vector2Dd(3, 2), TOLERANCE));
        expectEq(0, PlanarPolygonClipper.classifyPoint(polygon, new Vector2Dd(0.05, 2), 0.1));
    });

    it("clipSegmentToClosedPolygonSkipsTheHole", () => {
        // Arrange: the line y = 2 crosses the ring in [0, 1] and [3, 4]
        const polygon = new Polygon2D();
        addRectangle(polygon, 0, 0, 4, 4);
        addRectangle(polygon, 1, 1, 3, 3);
        const pieces: Vector2Dd[] = [];

        // Act
        PlanarPolygonClipper.clipSegmentToClosedPolygon(
            polygon,
            new Vector2Dd(5, 2),
            new Vector2Dd(-1, 2),
            TOLERANCE,
            pieces,
        );

        // Assert: from the start of the segment to its end
        expectEq(4, pieces.length);
        expectNear(4.0, pieces[0]!.x(), TOLERANCE);
        expectNear(3.0, pieces[1]!.x(), TOLERANCE);
        expectNear(1.0, pieces[2]!.x(), TOLERANCE);
        expectNear(0.0, pieces[3]!.x(), TOLERANCE);
    });

    it("clipSegmentToClosedPolygonJoinsThePartsOfASegmentInside", () => {
        // Arrange: two rectangles that share the edge x = 1, and a loop without area
        const polygon = new Polygon2D();
        addRectangle(polygon, 0, 0, 1, 1);
        addRectangle(polygon, 1, 0, 2, 1);
        polygon.nextLoop();
        polygon.addVertex(0, 0);
        const pieces: Vector2Dd[] = [];
        const none: Vector2Dd[] = [];

        // Act
        PlanarPolygonClipper.clipSegmentToClosedPolygon(
            polygon,
            new Vector2Dd(0.25, 0.5),
            new Vector2Dd(1.75, 0.5),
            TOLERANCE,
            pieces,
        );
        PlanarPolygonClipper.clipSegmentToClosedPolygon(
            polygon,
            new Vector2Dd(0.5, 0.5),
            new Vector2Dd(0.5, 0.5),
            TOLERANCE,
            none,
        );

        // Assert
        expectEq(2, pieces.length);
        expectNear(0.25, pieces[0]!.x(), TOLERANCE);
        expectNear(1.75, pieces[1]!.x(), TOLERANCE);
        expectEq(0, none.length);
    });

    it("copyPolygonDropsTheLoopsWithoutArea", () => {
        // Arrange
        const source = new Polygon2D();
        source.addVertex(9, 9);
        source.nextLoop();
        PlanarPolygonClipper.setPolygon(rectangle(0, 0, 4, 4), source);
        source.nextLoop();
        PlanarPolygonClipper.setPolygon(rectangle(1, 1, 3, 3), source);
        const target = new Polygon2D();

        // Act
        PlanarPolygonClipper.copyPolygon(source, target);

        // Assert
        expectEq(2, target.getLoops().length);
        expectEq(1, PlanarPolygonClipper.classifyPoint(target, new Vector2Dd(0.5, 2), TOLERANCE));
        expectEq(-1, PlanarPolygonClipper.classifyPoint(target, new Vector2Dd(2, 2), TOLERANCE));
    });

    it("hasAreaNeedsALoopOfThreeVertices", () => {
        // Arrange
        const polygon = new Polygon2D();
        polygon.addVertex(0, 0);
        polygon.addVertex(1, 0);

        // Act / Assert
        expectFalse(PlanarPolygonClipper.hasArea(polygon));
        polygon.addVertex(0, 1);
        expectTrue(PlanarPolygonClipper.hasArea(polygon));
    });

    it("sanitizePolygonMergesVerticesAndDropsSlivers", () => {
        // Arrange: a square with a repeated vertex, a collinear one and a last vertex
        // on the first; a sliver of width 1e-6; and a square of side 1
        const source = new Polygon2D();
        source.addVertex(0, 0);
        source.addVertex(2, 0);
        source.addVertex(4, 0);
        source.addVertex(4, 1.0e-8);
        source.addVertex(4, 4);
        source.addVertex(0, 4);
        source.addVertex(0, 1.0e-8);
        source.nextLoop();
        PlanarPolygonClipper.setPolygon(rectangle(10, 0, 14, 1.0e-6), source);
        source.nextLoop();
        PlanarPolygonClipper.setPolygon(rectangle(20, 0, 21, 1), source);
        source.nextLoop();
        PlanarPolygonClipper.setPolygon(rectangle(30, 0, 30, 0), source);
        const target = new Polygon2D();

        // Act
        PlanarPolygonClipper.sanitizePolygon(source, 1.0e-7, 1.0e-5, target);

        // Assert
        expectEq(2, target.getLoops().length);
        expectEq(4, target.getLoops()[0]!.getVertices().length);
        expectEq(4, target.getLoops()[1]!.getVertices().length);
        expectEq(1, PlanarPolygonClipper.classifyPoint(target, new Vector2Dd(2, 2), TOLERANCE));
        expectEq(1, PlanarPolygonClipper.classifyPoint(target, new Vector2Dd(20.5, 0.5), TOLERANCE));
    });

    it("convexHullOfAGridIsItsOutline", () => {
        // Arrange: the 25 points of a grid, the inner and collinear ones included
        const points: Vector2Dd[] = [];
        for (let i = 0; i < 25; i++) {
            const k = (i * 7) % 25;
            points.push(new Vector2Dd(k % 5, Math.trunc(k / 5)));
        }
        const hull: Vector2Dd[] = [];

        // Act
        PlanarPolygonClipper.convexHull(points, hull);

        // Assert: the four corners, counterclockwise
        expectEq(4, hull.length);
        expectDoubleEq(32.0, PlanarPolygonClipper.doubleSignedArea(hull));
    });

    it("convexHullOfTwoPointsIsBothInOrder", () => {
        // Arrange
        const points: Vector2Dd[] = [];
        points.push(new Vector2Dd(3, 1));
        points.push(new Vector2Dd(3, 0));
        const hull: Vector2Dd[] = [];

        // Act
        PlanarPolygonClipper.convexHull(points, hull);

        // Assert
        expectEq(2, hull.length);
        expectDoubleEq(0.0, hull[0]!.y());
        expectDoubleEq(1.0, hull[1]!.y());
    });

    it("clipToRightSideKeepsThePartAtTheRightOfTheDirection", () => {
        // Arrange: a square of side 2, and the line x = 0.5 upwards
        const square = new ArrayList<Vector2Dd>();
        square.add(new Vector2Dd(0, 0));
        square.add(new Vector2Dd(2, 0));
        square.add(new Vector2Dd(2, 2));
        square.add(new Vector2Dd(0, 2));

        // Act
        const right = PlanarPolygonClipper.clipToRightSide(square, new Vector2Dd(0.5, 7), new Vector2Dd(0, 3), 0.001);
        const touched = PlanarPolygonClipper.clipToRightSide(
            square,
            new Vector2Dd(0.0005, 0),
            new Vector2Dd(0, 1),
            0.001,
        );
        const nothing = PlanarPolygonClipper.clipToRightSide(square, new Vector2Dd(2, 0), new Vector2Dd(0, 1), 0.001);
        const withoutLine = PlanarPolygonClipper.clipToRightSide(
            square,
            new Vector2Dd(1, 1),
            new Vector2Dd(0, 0),
            0.001,
        );

        // Assert
        expectDoubleEq(6.0, PlanarPolygonClipper.doubleSignedArea(right.toArray()));
        expectDoubleEq(8.0, PlanarPolygonClipper.doubleSignedArea(touched.toArray()));
        expectEq(0, nothing.size());
        expectEq(4, withoutLine.size());
    });

    it("clipToHalfPlaneCutsAContour", () => {
        // Arrange: a triangle, and the half-planes x >= 1, x >= -1 and x >= 3
        const triangle: Vertex2D[] = [];
        triangle.push(new Vertex2D(0, 0));
        triangle.push(new Vertex2D(2, 0));
        triangle.push(new Vertex2D(2, 2));

        // Act
        const part = PlanarPolygonClipper.clipToHalfPlane(triangle, 1, 0, -1);

        // Assert
        expectEq(4, part.length);
        expectDoubleEq(3.0, PlanarPolygonClipper.doubleSignedArea(part));
        expectEq(3, PlanarPolygonClipper.clipToHalfPlane(triangle, 1, 0, 1).length);
        expectEq(0, PlanarPolygonClipper.clipToHalfPlane(triangle, 1, 0, -3).length);
    });
});
