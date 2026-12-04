package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.earClipping;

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
Polygons with many holes: each hole is joined to the outer contour by a
bridge, and a vertex may have several bridges.
*/
class EarClippingTriangulatorTest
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
                new EarClippingTriangulator().triangulate(polygon);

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

    @Test
    void given_aBridgeThroughAnotherVertex_when_triangulated_then_itIsAvoided()
    {
        // 1. Arrange
        // Holes with their vertices in the same horizontal lines
        Polygon2D polygon = new Polygon2D();
        polygon.addVertex(0, 0);
        polygon.addVertex(8, 0);
        polygon.addVertex(8, 2);
        polygon.addVertex(0, 2);
        for ( int i = 0; i < 4; i++ ) {
            polygon.nextLoop();
            polygon.addVertex(2*i + 0.5, 1);
            polygon.addVertex(2*i + 1, 0.5);
            polygon.addVertex(2*i + 1.5, 1);
            polygon.addVertex(2*i + 1, 1.5);
        }

        // Action
        PolygonTriangulation result =
            new EarClippingTriangulator().triangulate(polygon);

        // Assert
        double area = 0;
        for ( int i = 0; i < result.getTriangleCount(); i++ ) {
            assertThat(result.computeSignedArea(i)).isPositive();
            area += result.computeSignedArea(i);
        }
        assertThat(area).isCloseTo(14, within(1e-9));
        assertThat(result.getTriangleCount()).isEqualTo(20 + 8 - 2);
    }

    @Test
    void given_aHoleThatCrossesTheOuterContour_when_triangulated_then_itIsRejected()
    {
        // 1. Arrange
        Polygon2D polygon = new Polygon2D();
        polygon.addVertex(0, 0);
        polygon.addVertex(4, 0);
        polygon.addVertex(4, 4);
        polygon.addVertex(0, 4);
        polygon.nextLoop();
        polygon.addVertex(3, 1);
        polygon.addVertex(5, 1);
        polygon.addVertex(5, 3);
        polygon.addVertex(3, 3);

        // Action / Assert
        assertThatThrownBy(() -> new EarClippingTriangulator().triangulate(polygon))
            .isInstanceOf(VSDKFatalException.class);
    }
}
