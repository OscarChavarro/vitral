package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import java.util.ArrayList;
import java.util.Random;

import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The stages of Seidel's algorithm, used directly: the outer contour has to be
counterclockwise and the holes clockwise.
*/
class _MonotoneTest
{
    private final ArrayList<double[]> contours = new ArrayList<>();

    /**
    Contour around a center, with the vertices at random distances of it
    */
    private static double[] createStar(Random random, double cx, double cy,
        double minimumRadius, double maximumRadius, int n, boolean isClockwise)
    {
        double[] contour = new double[2*n];
        for ( int i = 0; i < n; i++ ) {
            double angle = (i + 0.8*random.nextDouble())*2*Math.PI/n;
            double radius =
                minimumRadius + (maximumRadius - minimumRadius)*random.nextDouble();
            int k = isClockwise ? n - 1 - i : i;
            contour[2*k] = cx + radius*Math.cos(angle);
            contour[2*k+1] = cy + radius*Math.sin(angle);
        }
        return contour;
    }

    private static double signedArea(double[] contour)
    {
        double sum = 0;
        for ( int i = 0; i < contour.length; i += 2 ) {
            int j = (i + 2) % contour.length;
            sum += contour[i]*contour[j+1] - contour[j]*contour[i+1];
        }
        return sum/2;
    }

    @ParameterizedTest
    @ValueSource(ints = { 0, 1, 2, 3, 4, 5 })
    void given_orientedContours_when_decomposed_then_trianglesCoverThePolygon(int holes)
    {
        for ( int example = 0; example < 100; example++ ) {
            // 1. Arrange
            Random random = new Random(1000L*holes + example);
            contours.clear();
            contours.add(createStar(random, 0, 0, 6, 10, 10 + random.nextInt(50), false));
            for ( int i = 0; i < holes; i++ ) {
                double angle = i*2*Math.PI/holes;
                contours.add(createStar(random, 3*Math.cos(angle), 3*Math.sin(angle),
                    0.5, 1.5, 4 + random.nextInt(6), true));
            }
            int n = contours.stream().mapToInt(c -> c.length/2).sum();
            int[] sizes = contours.stream().mapToInt(c -> c.length/2).toArray();
            double[] vertices = contours.stream()
                .flatMapToDouble(java.util.Arrays::stream).toArray();
            double expectedArea =
                contours.stream().mapToDouble(_MonotoneTest::signedArea).sum();
            ArrayList<int[]> triangles = new ArrayList<>();

            // Action
            int segments = _SegmentTableBuilder.prepareSegments(
                vertices, n, sizes, sizes.length);
            _RandomSegmentOrder.generateRandomOrdering(segments);
            _Construct.constructTrapezoids(segments);
            int polygons = _Monotone.monotonateTrapezoids(segments);
            int count = _Monotone.triangulateMonotonePolygons(segments, polygons, triangles);

            // Assert
            assertThat(segments).isEqualTo(n);
            assertThat(count).isEqualTo(n + 2*holes - 2);
            double area = 0;
            for ( int i = 0; i < count; i++ ) {
                double[] triangle = new double[6];
                for ( int j = 0; j < 3; j++ ) {
                    // The vertices are numbered from 1
                    triangle[2*j] = vertices[2*(triangles.get(i)[j] - 1)];
                    triangle[2*j+1] = vertices[2*(triangles.get(i)[j] - 1) + 1];
                }
                assertThat(signedArea(triangle)).isPositive();
                area += signedArea(triangle);
            }
            assertThat(area).isCloseTo(expectedArea, within(1e-9));
        }
    }
}
