package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.planarPolygonClipper;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.geometry.element.Vertex2D;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The polygon and segment clipping of the discontinuity meshing, checked with
areas and points computed by hand on squares and triangles.
*/
class PlanarPolygonClipperTest {
    private static final double TOLERANCE = 1.0e-9;

    /** The rectangle of two opposite corners, counterclockwise */
    private static ArrayList<Vector2Dd> rectangle(double x0, double y0, double x1, double y1) {
        ArrayList<Vector2Dd> result = new ArrayList<>();
        result.add(new Vector2Dd(x0, y0));
        result.add(new Vector2Dd(x1, y0));
        result.add(new Vector2Dd(x1, y1));
        result.add(new Vector2Dd(x0, y1));
        return result;
    }

    /** Adds the rectangle as one more loop of the polygon */
    private static void addRectangle(Polygon2D polygon, double x0, double y0, double x1, double y1) {
        if ( PlanarPolygonClipper.hasArea(polygon) ) {
            polygon.nextLoop();
        }
        PlanarPolygonClipper.setPolygon(rectangle(x0, y0, x1, y1), polygon);
    }

    @Test
    void signedAreaIsPositiveCounterclockwiseAndNegativeClockwise() {
        // Arrange
        ArrayList<Vector2Dd> polygon = rectangle(1, 1, 4, 3);
        ArrayList<Vector2Dd> reversed = new ArrayList<>();
        for ( int i = 3; i >= 0; i-- ) {
            reversed.add(polygon.get(i));
        }

        // Act / Assert: twice the area 3 x 2
        expectDoubleEq(12.0, PlanarPolygonClipper.doubleSignedArea(polygon));
        expectDoubleEq(-12.0, PlanarPolygonClipper.doubleSignedArea(reversed));
    }

    @Test
    void makeCounterClockwiseReversesOnlyClockwisePolygons() {
        // Arrange
        ArrayList<Vector2Dd> polygon = rectangle(0, 0, 2, 1);
        ArrayList<Vector2Dd> clockwise = new ArrayList<>();
        clockwise.add(new Vector2Dd(0, 0));
        clockwise.add(new Vector2Dd(0, 1));
        clockwise.add(new Vector2Dd(2, 0));

        // Act
        PlanarPolygonClipper.makeCounterClockwise(polygon);
        PlanarPolygonClipper.makeCounterClockwise(clockwise);

        // Assert
        expectDoubleEq(2.0, polygon.get(1).x());
        expectDoubleEq(2.0, PlanarPolygonClipper.doubleSignedArea(clockwise));
        expectDoubleEq(2.0, clockwise.get(0).x());
    }

    @Test
    void clipSegmentToConvexKeepsThePartInside() {
        // Arrange: a horizontal segment that crosses the unit square
        final ArrayList<Vector2Dd> square = rectangle(0, 0, 1, 1);
        Vector2Dd a = new Vector2Dd(-1, 0.25);
        Vector2Dd b = new Vector2Dd(3, 0.25);

        // Act
        final boolean kept = PlanarPolygonClipper.clipSegmentToConvex(square, a, b, 0.0);

        // Assert
        expectTrue(kept);
        expectNear(0.0, a.x(), TOLERANCE);
        expectNear(1.0, b.x(), TOLERANCE);
        expectNear(0.25, a.y(), TOLERANCE);
        expectNear(0.25, b.y(), TOLERANCE);
    }

    @Test
    void clipSegmentToConvexRejectsSegmentsOutside() {
        // Arrange: one parallel to an edge, and one that passes by a corner
        ArrayList<Vector2Dd> square = rectangle(0, 0, 1, 1);
        Vector2Dd a = new Vector2Dd(-1, 1.5);
        Vector2Dd b = new Vector2Dd(3, 1.5);
        Vector2Dd c = new Vector2Dd(1.5, 0);
        Vector2Dd d = new Vector2Dd(0.9, 2);

        // Act / Assert
        expectFalse(PlanarPolygonClipper.clipSegmentToConvex(square, a, b, 0.0));
        expectFalse(PlanarPolygonClipper.clipSegmentToConvex(square, c, d, 0.0));
    }

    @Test
    void clipSegmentToConvexIgnoresRepeatedVerticesAndWidensByTheTolerance() {
        // Arrange: the first vertex of the square is there twice
        ArrayList<Vector2Dd> square = new ArrayList<>();
        square.add(new Vector2Dd(0, 0));
        square.add(new Vector2Dd(0, 0));
        square.add(new Vector2Dd(1, 0));
        square.add(new Vector2Dd(1, 1));
        square.add(new Vector2Dd(0, 1));
        Vector2Dd a = new Vector2Dd(0.5, -1);
        Vector2Dd b = new Vector2Dd(0.5, 2);

        // Act
        final boolean kept = PlanarPolygonClipper.clipSegmentToConvex(square, a, b, 0.125);

        // Assert
        expectTrue(kept);
        expectNear(-0.125, a.y(), TOLERANCE);
        expectNear(1.125, b.y(), TOLERANCE);
    }

    @Test
    void clipToConvexGivesTheIntersection() {
        // Arrange: overlap [0.5, 1] x [0.5, 1]
        ArrayList<Vector2Dd> clipped = new ArrayList<>();

        // Act
        PlanarPolygonClipper.clipToConvex(rectangle(0.5, 0.5, 2, 2), rectangle(0, 0, 1, 1), clipped);

        // Assert
        expectNear(0.5, PlanarPolygonClipper.doubleSignedArea(clipped), TOLERANCE);
        for ( int i = 0; i < clipped.size(); i++ ) {
            expectTrue(clipped.get(i).x() >= 0.5 - TOLERANCE && clipped.get(i).x() <= 1.0 + TOLERANCE);
            expectTrue(clipped.get(i).y() >= 0.5 - TOLERANCE && clipped.get(i).y() <= 1.0 + TOLERANCE);
        }
    }

    @Test
    void clipToConvexOfTheTwoSidesOfALineAddsUpToTheWhole() {
        // Arrange: the two halves of [0, 4] x [0, 4] beside the line x = 1.3
        ArrayList<Vector2Dd> triangle = new ArrayList<>();
        triangle.add(new Vector2Dd(0.2, 0.1));
        triangle.add(new Vector2Dd(3.7, 0.9));
        triangle.add(new Vector2Dd(1.1, 3.2));
        ArrayList<Vector2Dd> left = new ArrayList<>();
        ArrayList<Vector2Dd> right = new ArrayList<>();

        // Act
        PlanarPolygonClipper.clipToConvex(triangle, rectangle(0, 0, 1.3, 4), left);
        PlanarPolygonClipper.clipToConvex(triangle, rectangle(1.3, 0, 4, 4), right);

        // Assert
        expectGt(PlanarPolygonClipper.doubleSignedArea(left), 0.0);
        expectGt(PlanarPolygonClipper.doubleSignedArea(right), 0.0);
        expectNear(
            PlanarPolygonClipper.doubleSignedArea(triangle),
            PlanarPolygonClipper.doubleSignedArea(left) + PlanarPolygonClipper.doubleSignedArea(right), TOLERANCE);
    }

    @Test
    void clipToConvexOfDisjointPolygonsIsEmpty() {
        // Arrange
        ArrayList<Vector2Dd> clipped = new ArrayList<>();
        clipped.add(new Vector2Dd(7, 7));

        // Act
        PlanarPolygonClipper.clipToConvex(rectangle(3, 3, 4, 4), rectangle(0, 0, 1, 1), clipped);

        // Assert
        expectEq(0, clipped.size());
    }

    @Test
    void liesOnConvexBoundaryNeedsBothEndsOnOneEdge() {
        // Arrange
        ArrayList<Vector2Dd> square = rectangle(0, 0, 1, 1);

        // Act / Assert
        expectTrue(PlanarPolygonClipper.liesOnConvexBoundary(square, new Vector2Dd(1, 0.2), new Vector2Dd(1, 0.7), TOLERANCE));
        expectFalse(PlanarPolygonClipper.liesOnConvexBoundary(square, new Vector2Dd(1, 0.2), new Vector2Dd(0.5, 1), TOLERANCE));
    }

    @Test
    void classifyPointWithAHole() {
        // Arrange: a square of side 4 with a square hole of side 2, and a loop without area
        Polygon2D polygon = new Polygon2D();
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
    }

    @Test
    void clipSegmentToClosedPolygonSkipsTheHole() {
        // Arrange: the line y = 2 crosses the ring in [0, 1] and [3, 4]
        Polygon2D polygon = new Polygon2D();
        addRectangle(polygon, 0, 0, 4, 4);
        addRectangle(polygon, 1, 1, 3, 3);
        ArrayList<Vector2Dd> pieces = new ArrayList<>();

        // Act
        PlanarPolygonClipper.clipSegmentToClosedPolygon(polygon, new Vector2Dd(5, 2), new Vector2Dd(-1, 2), TOLERANCE, pieces);

        // Assert: from the start of the segment to its end
        expectEq(4, pieces.size());
        expectNear(4.0, pieces.get(0).x(), TOLERANCE);
        expectNear(3.0, pieces.get(1).x(), TOLERANCE);
        expectNear(1.0, pieces.get(2).x(), TOLERANCE);
        expectNear(0.0, pieces.get(3).x(), TOLERANCE);
    }

    @Test
    void clipSegmentToClosedPolygonJoinsThePartsOfASegmentInside() {
        // Arrange: two rectangles that share the edge x = 1, and a loop without area
        Polygon2D polygon = new Polygon2D();
        addRectangle(polygon, 0, 0, 1, 1);
        addRectangle(polygon, 1, 0, 2, 1);
        polygon.nextLoop();
        polygon.addVertex(0, 0);
        ArrayList<Vector2Dd> pieces = new ArrayList<>();
        ArrayList<Vector2Dd> none = new ArrayList<>();

        // Act
        PlanarPolygonClipper.clipSegmentToClosedPolygon(polygon, new Vector2Dd(0.25, 0.5), new Vector2Dd(1.75, 0.5), TOLERANCE, pieces);
        PlanarPolygonClipper.clipSegmentToClosedPolygon(polygon, new Vector2Dd(0.5, 0.5), new Vector2Dd(0.5, 0.5), TOLERANCE, none);

        // Assert
        expectEq(2, pieces.size());
        expectNear(0.25, pieces.get(0).x(), TOLERANCE);
        expectNear(1.75, pieces.get(1).x(), TOLERANCE);
        expectEq(0, none.size());
    }

    @Test
    void copyPolygonDropsTheLoopsWithoutArea() {
        // Arrange
        Polygon2D source = new Polygon2D();
        source.addVertex(9, 9);
        source.nextLoop();
        PlanarPolygonClipper.setPolygon(rectangle(0, 0, 4, 4), source);
        source.nextLoop();
        PlanarPolygonClipper.setPolygon(rectangle(1, 1, 3, 3), source);
        Polygon2D target = new Polygon2D();

        // Act
        PlanarPolygonClipper.copyPolygon(source, target);

        // Assert
        expectEq(2, target.getLoops().size());
        expectEq(1, PlanarPolygonClipper.classifyPoint(target, new Vector2Dd(0.5, 2), TOLERANCE));
        expectEq(-1, PlanarPolygonClipper.classifyPoint(target, new Vector2Dd(2, 2), TOLERANCE));
    }

    @Test
    void hasAreaNeedsALoopOfThreeVertices() {
        // Arrange
        Polygon2D polygon = new Polygon2D();
        polygon.addVertex(0, 0);
        polygon.addVertex(1, 0);

        // Act / Assert
        expectFalse(PlanarPolygonClipper.hasArea(polygon));
        polygon.addVertex(0, 1);
        expectTrue(PlanarPolygonClipper.hasArea(polygon));
    }

    @Test
    void sanitizePolygonMergesVerticesAndDropsSlivers() {
        // Arrange: a square with a repeated vertex, a collinear one and a last vertex
        // on the first; a sliver of width 1e-6; and a square of side 1
        Polygon2D source = new Polygon2D();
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
        Polygon2D target = new Polygon2D();

        // Act
        PlanarPolygonClipper.sanitizePolygon(source, 1.0e-7, 1.0e-5, target);

        // Assert
        expectEq(2, target.getLoops().size());
        expectEq(4, target.getLoops().get(0).getVertices().size());
        expectEq(4, target.getLoops().get(1).getVertices().size());
        expectEq(1, PlanarPolygonClipper.classifyPoint(target, new Vector2Dd(2, 2), TOLERANCE));
        expectEq(1, PlanarPolygonClipper.classifyPoint(target, new Vector2Dd(20.5, 0.5), TOLERANCE));
    }

    @Test
    void convexHullOfAGridIsItsOutline() {
        // Arrange: the 25 points of a grid, the inner and collinear ones included
        ArrayList<Vector2Dd> points = new ArrayList<>();
        for ( int i = 0; i < 25; i++ ) {
            final int k = (i * 7) % 25;
            points.add(new Vector2Dd(k % 5, k / 5));
        }
        ArrayList<Vector2Dd> hull = new ArrayList<>();

        // Act
        PlanarPolygonClipper.convexHull(points, hull);

        // Assert: the four corners, counterclockwise
        expectEq(4, hull.size());
        expectDoubleEq(32.0, PlanarPolygonClipper.doubleSignedArea(hull));
    }

    @Test
    void convexHullOfTwoPointsIsBothInOrder() {
        // Arrange
        ArrayList<Vector2Dd> points = new ArrayList<>();
        points.add(new Vector2Dd(3, 1));
        points.add(new Vector2Dd(3, 0));
        ArrayList<Vector2Dd> hull = new ArrayList<>();

        // Act
        PlanarPolygonClipper.convexHull(points, hull);

        // Assert
        expectEq(2, hull.size());
        expectDoubleEq(0.0, hull.get(0).y());
        expectDoubleEq(1.0, hull.get(1).y());
    }

    @Test
    void clipToRightSideKeepsThePartAtTheRightOfTheDirection() {
        // Arrange: a square of side 2, and the line x = 0.5 upwards
        ArrayList<Vector2Dd> square = new ArrayList<Vector2Dd>();
        square.add(new Vector2Dd(0, 0));
        square.add(new Vector2Dd(2, 0));
        square.add(new Vector2Dd(2, 2));
        square.add(new Vector2Dd(0, 2));

        // Act
        final ArrayList<Vector2Dd> right =
            PlanarPolygonClipper.clipToRightSide(square, new Vector2Dd(0.5, 7), new Vector2Dd(0, 3), 0.001);
        final ArrayList<Vector2Dd> touched =
            PlanarPolygonClipper.clipToRightSide(square, new Vector2Dd(0.0005, 0), new Vector2Dd(0, 1), 0.001);
        final ArrayList<Vector2Dd> nothing =
            PlanarPolygonClipper.clipToRightSide(square, new Vector2Dd(2, 0), new Vector2Dd(0, 1), 0.001);
        final ArrayList<Vector2Dd> withoutLine =
            PlanarPolygonClipper.clipToRightSide(square, new Vector2Dd(1, 1), new Vector2Dd(0, 0), 0.001);

        // Assert
        expectDoubleEq(6.0, PlanarPolygonClipper.doubleSignedArea(right));
        expectDoubleEq(8.0, PlanarPolygonClipper.doubleSignedArea(touched));
        expectEq(0, nothing.size());
        expectEq(4, withoutLine.size());
    }

    @Test
    void clipToHalfPlaneCutsAContour() {
        // Arrange: a triangle, and the half-planes x >= 1, x >= -1 and x >= 3
        ArrayList<Vertex2D> triangle = new ArrayList<Vertex2D>();
        triangle.add(new Vertex2D(0, 0));
        triangle.add(new Vertex2D(2, 0));
        triangle.add(new Vertex2D(2, 2));

        // Act
        final ArrayList<Vector2Dd> part = PlanarPolygonClipper.clipToHalfPlane(triangle, 1, 0, -1);

        // Assert
        expectEq(4, part.size());
        expectDoubleEq(3.0, PlanarPolygonClipper.doubleSignedArea(part));
        expectEq(3, PlanarPolygonClipper.clipToHalfPlane(triangle, 1, 0, 1).size());
        expectEq(0, PlanarPolygonClipper.clipToHalfPlane(triangle, 1, 0, -3).size());
    }
}
