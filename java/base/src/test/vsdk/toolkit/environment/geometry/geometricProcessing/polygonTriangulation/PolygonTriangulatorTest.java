package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition.MonotoneDecompositionTriangulator;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

class PolygonTriangulatorTest
{
    private static void addSquare(Polygon2D polygon, double minimum, double maximum, boolean isClockwise)
    {
        polygon.addVertex(minimum, minimum);
        if ( isClockwise ) {
            polygon.addVertex(minimum, maximum);
            polygon.addVertex(maximum, maximum);
            polygon.addVertex(maximum, minimum);
        }
        else {
            polygon.addVertex(maximum, minimum);
            polygon.addVertex(maximum, maximum);
            polygon.addVertex(minimum, maximum);
        }
    }

    private static void checkSquareWithHole(boolean isOuterClockwise, boolean isHoleClockwise)
    {
        Polygon2D polygon = new Polygon2D();
        addSquare(polygon, 0.0, 4.0, isOuterClockwise);
        polygon.nextLoop();
        addSquare(polygon, 1.0, 3.0, isHoleClockwise);

        PolygonTriangulator triangulator = new MonotoneDecompositionTriangulator();
        PolygonTriangulation triangulation = triangulator.triangulate(polygon);

        expectEq(8, triangulation.getInputVertexCount());
        expectEq(8, triangulation.getVertexCount());
        expectEq(8, triangulation.getTriangleCount());
        expectTrue(triangulation.getVertex(4).equals(new Vector2Dd(1.0, 1.0)));
        double area = 0.0;
        for ( int i = 0; i < triangulation.getTriangleCount(); ++i ) {
            expectGt(triangulation.computeSignedArea(i), 0.0);
            area += triangulation.computeSignedArea(i);
        }
        expectNear(12.0, area, 1e-12);
    }

    @Test
    void monotoneDecompositionCoversSquareWithHole()
    {
        checkSquareWithHole(false, true);
        checkSquareWithHole(false, false);
        checkSquareWithHole(true, true);
        checkSquareWithHole(true, false);
    }

    @Test
    void monotoneDecompositionOfEmptyPolygonHasNoTriangles()
    {
        Polygon2D polygon = new Polygon2D();
        PolygonTriangulation triangulation = new MonotoneDecompositionTriangulator().triangulate(polygon);
        expectEq(0, triangulation.getVertexCount());
        expectEq(0, triangulation.getTriangleCount());
    }

    @Test
    void addedVerticesFollowTheOnesOfThePolygon()
    {
        Polygon2D polygon = new Polygon2D();
        addSquare(polygon, 0.0, 2.0, false);
        PolygonTriangulation triangulation = new PolygonTriangulation(polygon);
        expectEq(0, triangulation.getTriangleCount());
        expectEq(4, triangulation.addVertex(new Vector2Dd(1.0, 1.0)));
        triangulation.addTriangle(0, 1, 4);
        expectEq(4, triangulation.getInputVertexCount());
        expectEq(5, triangulation.getVertexCount());
        expectEq(4, triangulation.getTriangleVertexIndex(0, 2));
        expectDoubleEq(1.0, triangulation.computeSignedArea(0));
    }
}
