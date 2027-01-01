package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.genericPolygonClipper;

import java.util.ArrayList;
import java.util.List;
import java.util.Random;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.geometry.surface.polygon._Polygon2DContour;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Union of the contours of a polygon which share edges. The contours of the
operand are counterclockwise, and in the result the interior stays at the
left: its signed area is the area of the union.
*/
class PolygonTopologicalMergerTest
{
    private static final double EPSILON = 1e-9;

    /** The new polygons have an empty contour, that the first one uses. */
    private static void startContour(Polygon2D polygon)
    {
        if ( !polygon.getLoops().get(polygon.getLoops().size() - 1).getVertices().isEmpty() ) {
            polygon.nextLoop();
        }
    }

    private static void addRectangle(Polygon2D polygon, double x0, double y0, double x1, double y1)
    {
        startContour(polygon);
        polygon.addVertex(x0, y0);
        polygon.addVertex(x1, y0);
        polygon.addVertex(x1, y1);
        polygon.addVertex(x0, y1);
    }

    private static double areaOf(Polygon2D polygon)
    {
        double area = 0;
        for ( _Polygon2DContour contour : polygon.getLoops() ) {
            List<Vertex2D> v = contour.getVertices();
            for ( int j = 0; j < v.size(); j++ ) {
                Vertex2D a = v.get(j);
                Vertex2D b = v.get((j + 1) % v.size());
                area += (a.getX()*b.getY() - b.getX()*a.getY())/2;
            }
        }
        return area;
    }

    private static double lengthOf(Polygon2D polygon)
    {
        double length = 0;
        for ( _Polygon2DContour contour : polygon.getLoops() ) {
            List<Vertex2D> v = contour.getVertices();
            for ( int j = 0; j < v.size(); j++ ) {
                Vertex2D a = v.get(j);
                Vertex2D b = v.get((j + 1) % v.size());
                length += Math.hypot(a.getX() - b.getX(), a.getY() - b.getY());
            }
        }
        return length;
    }

    @Test
    void given_twoSquaresWithACommonEdge_when_merged_then_theEdgeIsRemoved()
    {
        // 1. Arrange
        Polygon2D polygon = new Polygon2D();
        addRectangle(polygon, 0, 0, 1, 1);
        addRectangle(polygon, 1, 0, 2, 1);

        // Action
        new PolygonTopologicalMerger().mergeInPlace(polygon);

        // Assert
        assertThat(polygon.getLoops()).hasSize(1);
        assertThat(areaOf(polygon)).isCloseTo(2, within(EPSILON));
        assertThat(lengthOf(polygon)).isCloseTo(6, within(EPSILON));
    }

    /** The common line has a vertex of the upper squares in the middle of the lower edge. */
    @Test
    void given_edgesOfDifferentLength_when_merged_then_theyAreDividedAndRemoved()
    {
        // 1. Arrange
        Polygon2D polygon = new Polygon2D();
        addRectangle(polygon, 0, 0, 2, 1);
        addRectangle(polygon, 0, 1, 1, 2);
        addRectangle(polygon, 1, 1, 2, 2);

        // Action
        new PolygonTopologicalMerger().mergeInPlace(polygon);

        // Assert
        assertThat(polygon.getLoops()).hasSize(1);
        assertThat(areaOf(polygon)).isCloseTo(4, within(EPSILON));
        assertThat(lengthOf(polygon)).isCloseTo(8, within(EPSILON));
    }

    private static double minimumX(Polygon2D polygon, int loop)
    {
        return polygon.getLoops().get(loop).getVertices().stream().mapToDouble(vertex -> vertex.getX()).min().orElseThrow();
    }

    /** Near the origin the contours are found by an index, and far from it one by one. */
    @ParameterizedTest
    @ValueSource(doubles = { 0, -3, 3.0e6 })
    void given_repeatedContours_when_merged_then_onlyOneIsKept(double x)
    {
        // 1. Arrange
        Polygon2D polygon = new Polygon2D();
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
        assertThat(polygon.getLoops()).hasSize(2);
        assertThat(lengthOf(polygon)).isCloseTo(8, within(1e-6));
        // The order of the contours is not given
        double first = minimumX(polygon, 0);
        double second = minimumX(polygon, 1);
        assertThat(Math.min(first, second)).isCloseTo(x, within(1e-6));
        assertThat(Math.max(first, second)).isCloseTo(x + 5, within(1e-6));
    }

    /** The contours far from the origin are also compared with the ones near it. */
    @Test
    void given_contoursNearAndFarFromTheOrigin_when_merged_then_allAreCompared()
    {
        // 1. Arrange
        Polygon2D polygon = new Polygon2D();
        for ( double x : new double[] {3.0e6, 0, 3.0e6, 0, 7} ) {
            addRectangle(polygon, x, 0, x + 1, 1);
        }

        // Action
        new PolygonTopologicalMerger().mergeInPlace(polygon);

        // Assert
        assertThat(polygon.getLoops()).hasSize(3);
        assertThat(lengthOf(polygon)).isCloseTo(12, within(1e-6));
    }

    @Test
    void given_oppositeContours_when_merged_then_nothingIsLeft()
    {
        // 1. Arrange
        Polygon2D polygon = new Polygon2D();
        addRectangle(polygon, 0, 0, 1, 1);
        polygon.nextLoop();
        polygon.addVertex(0, 1);
        polygon.addVertex(1, 1);
        polygon.addVertex(1, 0);
        polygon.addVertex(0, 0);

        // Action
        new PolygonTopologicalMerger().mergeInPlace(polygon);

        // Assert
        assertThat(polygon.getLoops()).hasSize(1);
        assertThat(polygon.getLoops().get(0).getVertices()).isEmpty();
    }

    @Test
    void given_degeneratedContours_when_merged_then_theyAreCleanedOrRemoved()
    {
        // 1. Arrange
        Polygon2D polygon = new Polygon2D();
        // A square with repeated vertices, vertices in the middle of its edges, and closed
        double[][] square = {
            {0, 0}, {1, 0}, {2, 0}, {2, 0}, {2, 2}, {1, 2}, {0, 2}, {0, 1}, {0, 0}};
        for ( double[] p : square ) {
            polygon.addVertex(p[0], p[1], 0.25, 0.5, 0.75);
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
        assertThat(polygon.getLoops()).hasSize(1);
        assertThat(polygon.getLoops().get(0).getVertices()).hasSize(4).allSatisfy(v -> {
            assertThat(v.getColor().r()).isEqualTo(0.25);
            assertThat(v.getColor().g()).isEqualTo(0.5);
            assertThat(v.getColor().b()).isEqualTo(0.75);
        });
        assertThat(areaOf(polygon)).isCloseTo(4, within(EPSILON));
    }

    @Test
    void given_noContours_when_merged_then_thereIsAnEmptyOne()
    {
        // 1. Arrange
        Polygon2D polygon = new Polygon2D();

        // Action
        new PolygonTopologicalMerger().mergeInPlace(polygon);
        new PolygonTopologicalMerger().mergeInPlace(null);

        // Assert
        assertThat(polygon.getLoops()).hasSize(1);
        assertThat(polygon.getLoops().get(0).getVertices()).isEmpty();
    }

    @Test
    void given_aGapSmallerThanTheTolerance_when_merged_then_itIsClosed()
    {
        // 1. Arrange
        Polygon2D polygon = new Polygon2D();
        Polygon2D separated = new Polygon2D();
        addRectangle(polygon, 0, 0, 1, 1);
        addRectangle(polygon, 1.004, 0, 2, 1);
        addRectangle(separated, 0, 0, 1, 1);
        addRectangle(separated, 1.004, 0, 2, 1);

        // Action
        new PolygonTopologicalMerger().mergeInPlace(polygon, 0.01);
        new PolygonTopologicalMerger().mergeInPlace(separated);

        // Assert
        assertThat(polygon.getLoops()).hasSize(1);
        assertThat(areaOf(polygon)).isCloseTo(2, within(0.01));
        assertThat(separated.getLoops()).hasSize(2);
        assertThat(areaOf(separated)).isCloseTo(1.996, within(EPSILON));
    }

    /**
    Some cells of a grid, each one divided in two triangles, in any order: the
    boundary has the sides between a cell of the set and one which is not in it.
    */
    @Test
    void given_randomCellsOfAGrid_when_merged_then_onlyTheirBoundaryIsLeft()
    {
        for ( int example = 0; example < 50; example++ ) {
            // 1. Arrange
            Random random = new Random(example);
            int n = 6;
            boolean[][] cells = new boolean[n+2][n+2];
            int numberOfCells = 0;
            List<int[]> triangles = new ArrayList<>();
            for ( int i = 1; i <= n; i++ ) {
                for ( int j = 1; j <= n; j++ ) {
                    cells[i][j] = example == 0 || random.nextInt(3) > 0;
                    if ( cells[i][j] ) {
                        numberOfCells++;
                        triangles.add(random.nextInt(triangles.size() + 1), new int[] {i, j, 0});
                        triangles.add(random.nextInt(triangles.size() + 1), new int[] {i, j, 1});
                    }
                }
            }
            int sides = 0;
            for ( int i = 0; i <= n; i++ ) {
                for ( int j = 0; j <= n; j++ ) {
                    sides += (cells[i][j] != cells[i+1][j] ? 1 : 0) + (cells[i][j] != cells[i][j+1] ? 1 : 0);
                }
            }
            Polygon2D polygon = new Polygon2D();
            for ( int[] t : triangles ) {
                startContour(polygon);
                polygon.addVertex(t[0], t[1]);
                polygon.addVertex(t[0] + 1, t[1] + t[2]);
                polygon.addVertex(t[0] + 1 - t[2], t[1] + 1);
            }

            // Action
            new PolygonTopologicalMerger().mergeInPlace(polygon);

            // Assert
            assertThat(areaOf(polygon)).as("example %d", example).isCloseTo(numberOfCells, within(EPSILON));
            assertThat(lengthOf(polygon)).as("example %d", example).isCloseTo(sides, within(EPSILON));
        }
    }
}
