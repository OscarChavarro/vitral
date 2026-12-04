package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulation;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;

/**
Polygons with many holes, with many vertices, of any size and with their
contours in any direction.
*/
class MonotoneDecompositionTriangulatorTest
{
    private long seed;
    private double expectedArea;
    private int vertexCount;
    private int holeCount;

    /** Pseudorandom number from 0 to 1, the same in every port */
    private double nextRandom()
    {
        seed = (seed*16807L) % 65521L;
        return seed/65521.0;
    }

    /**
    Square with one triangular hole in each cell of a grid of unit cells
    */
    private Polygon2D createSquareWithHoles(int cells)
    {
        Polygon2D polygon = new Polygon2D();
        polygon.addVertex(0, 0);
        polygon.addVertex(cells, 0);
        polygon.addVertex(cells, cells);
        polygon.addVertex(0, cells);
        expectedArea = cells*cells;
        vertexCount = 4;
        holeCount = cells*cells;
        for ( int i = 0; i < cells; i++ ) {
            for ( int j = 0; j < cells; j++ ) {
                double x0 = i + 0.1 + 0.2*nextRandom();
                double y0 = j + 0.1 + 0.2*nextRandom();
                double x1 = i + 0.7 + 0.2*nextRandom();
                double y1 = j + 0.1 + 0.8*nextRandom();
                double x2 = i + 0.1 + 0.8*nextRandom();
                double y2 = j + 0.91 + 0.05*nextRandom();
                polygon.nextLoop();
                polygon.addVertex(x0, y0);
                polygon.addVertex(x1, y1);
                polygon.addVertex(x2, y2);
                expectedArea -= Math.abs((x1 - x0)*(y2 - y0) - (y1 - y0)*(x2 - x0))/2;
                vertexCount += 3;
            }
        }
        return polygon;
    }

    @ParameterizedTest
    @ValueSource(ints = { 1, 2, 3, 4, 6, 9 })
    void given_aSquareWithManyHoles_when_triangulated_then_isCoveredWithoutTheHoles(int cells)
    {
        for ( int example = 1; example <= 20; example++ ) {
            // 1. Arrange
            seed = 100*cells + example;
            Polygon2D polygon = createSquareWithHoles(cells);

            // Action
            PolygonTriangulation result =
                new MonotoneDecompositionTriangulator().triangulate(polygon);

            // Assert
            double area = 0;
            for ( int i = 0; i < result.getTriangleCount(); i++ ) {
                assertThat(result.computeSignedArea(i)).isPositive();
                area += result.computeSignedArea(i);
            }
            assertThat(area).isCloseTo(expectedArea, within(1e-9));
            assertThat(result.getTriangleCount()).isEqualTo(vertexCount + 2*holeCount - 2);
        }
    }

    /**
    Star with a hole of the same shape. Both contours have the given number of
    vertices.
    */
    private Polygon2D createStarWithHole(
        int contourSize, double size, boolean isOuterClockwise, boolean isHoleClockwise)
    {
        Polygon2D polygon = new Polygon2D();
        double[] radius = new double[contourSize];
        for ( int i = 0; i < contourSize; i++ ) {
            radius[i] = (0.6 + 0.4*nextRandom())*size;
        }
        expectedArea = 0;
        for ( int contour = 0; contour < 2; contour++ ) {
            double factor = contour == 0 ? 1 : 0.5;
            boolean isClockwise = contour == 0 ? isOuterClockwise : isHoleClockwise;
            if ( contour > 0 ) {
                polygon.nextLoop();
            }
            for ( int i = 0; i < contourSize; i++ ) {
                int k = isClockwise ? contourSize - 1 - i : i;
                double angle = 2*Math.PI*k/contourSize;
                polygon.addVertex(factor*radius[k]*Math.cos(angle),
                    factor*radius[k]*Math.sin(angle));
                expectedArea += (contour == 0 ? 1 : -1)*factor*factor*
                    radius[i]*radius[(i + 1) % contourSize]*
                    Math.sin(2*Math.PI/contourSize)/2;
            }
        }
        vertexCount = 2*contourSize;
        return polygon;
    }

    private void checkStarWithHole(Polygon2D polygon)
    {
        // Action
        PolygonTriangulation result =
            new MonotoneDecompositionTriangulator().triangulate(polygon);

        // Assert
        double area = 0;
        for ( int i = 0; i < result.getTriangleCount(); i++ ) {
            assertThat(result.computeSignedArea(i)).isPositive();
            area += result.computeSignedArea(i);
        }
        assertThat(area/expectedArea).isCloseTo(1, within(1e-9));
        assertThat(result.getTriangleCount()).isEqualTo(vertexCount);
    }

    @ParameterizedTest
    @ValueSource(ints = { 50, 100, 101, 300, 1000 })
    void given_contoursInAnyDirection_when_triangulated_then_theyAreCovered(int contourSize)
    {
        for ( int direction = 0; direction < 4; direction++ ) {
            // 1. Arrange
            seed = contourSize;
            Polygon2D polygon = createStarWithHole(
                contourSize, 10, (direction & 1) != 0, (direction & 2) != 0);

            // Action / Assert
            checkStarWithHole(polygon);
        }
    }

    @ParameterizedTest
    @ValueSource(doubles = { 1e-9, 1e-4, 1, 1e4, 1e12 })
    void given_aPolygonOfAnySize_when_triangulated_then_itIsCovered(double size)
    {
        // 1. Arrange
        seed = 7;
        Polygon2D polygon = createStarWithHole(20, size, false, true);

        // Action / Assert
        checkStarWithHole(polygon);
    }

    @Test
    void given_anIslandInAHole_when_triangulated_then_bothRegionsAreCovered()
    {
        // 1. Arrange
        Polygon2D polygon = new Polygon2D();
        for ( int i = 0; i < 3; i++ ) {
            if ( i > 0 ) {
                polygon.nextLoop();
            }
            polygon.addVertex(i, i);
            polygon.addVertex(10 - i, i);
            polygon.addVertex(10 - i, 10 - i);
            polygon.addVertex(i, 10 - i);
        }

        // Action
        PolygonTriangulation result =
            new MonotoneDecompositionTriangulator().triangulate(polygon);

        // Assert
        double area = 0;
        for ( int i = 0; i < result.getTriangleCount(); i++ ) {
            assertThat(result.computeSignedArea(i)).isPositive();
            area += result.computeSignedArea(i);
        }
        assertThat(area).isCloseTo(100 - 64 + 36, within(1e-9));
        assertThat(result.getTriangleCount()).isEqualTo(8 + 2);
    }

    @Test
    void given_aContourThatCrossesItself_when_triangulated_then_itIsRejected()
    {
        // 1. Arrange
        Polygon2D polygon = new Polygon2D();
        polygon.addVertex(0, 0);
        polygon.addVertex(4, 4);
        polygon.addVertex(4, 0);
        polygon.addVertex(0, 3);

        // Action / Assert
        assertThatThrownBy(() -> new MonotoneDecompositionTriangulator().triangulate(polygon))
            .isInstanceOf(VSDKFatalException.class);
    }

    /**
    A contour of this size is too much for a recursive visit of the trapezoids
    */
    @Test
    void given_manyVertices_when_triangulated_then_thePolygonIsCovered()
    {
        // 1. Arrange
        int n = 100000;
        Polygon2D polygon = new Polygon2D();
        for ( int i = 0; i < n; i++ ) {
            polygon.addVertex(10*Math.cos(i*2*Math.PI/n), 10*Math.sin(i*2*Math.PI/n));
        }
        double expectedArea = 50*n*Math.sin(2*Math.PI/n);

        // Action
        PolygonTriangulation result =
            new MonotoneDecompositionTriangulator().triangulate(polygon);

        // Assert
        double area = 0;
        for ( int i = 0; i < result.getTriangleCount(); i++ ) {
            area += result.computeSignedArea(i);
        }
        assertThat(area/expectedArea).isCloseTo(1, within(1e-9));
        assertThat(result.getTriangleCount()).isEqualTo(n - 2);
    }

    /**
    The order of the vertices is exact, without a tolerance in y
    */
    @ParameterizedTest
    @ValueSource(doubles = { 1, 1e-9, 1e-10, 1e-11 })
    void given_aVeryFlatPolygon_when_triangulated_then_itIsCovered(double height)
    {
        // 1. Arrange
        int n = 12;
        Polygon2D polygon = new Polygon2D();
        for ( int i = 0; i < n; i++ ) {
            polygon.addVertex(i, (i % 2)*5*height);
        }
        for ( int i = n - 1; i >= 0; i-- ) {
            polygon.addVertex(i, ((i % 2)*5 + 1)*height);
        }

        // Action
        PolygonTriangulation result =
            new MonotoneDecompositionTriangulator().triangulate(polygon);

        // Assert
        double area = 0;
        for ( int i = 0; i < result.getTriangleCount(); i++ ) {
            assertThat(result.computeSignedArea(i)).isPositive();
            area += result.computeSignedArea(i);
        }
        assertThat(area/height).isCloseTo(n - 1, within(1e-9));
        assertThat(result.getTriangleCount()).isEqualTo(2*n - 2);
    }
}
