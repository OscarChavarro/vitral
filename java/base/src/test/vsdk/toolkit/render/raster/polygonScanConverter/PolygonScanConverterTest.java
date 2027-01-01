package vsdk.toolkit.render.raster.polygonScanConverter;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.convexPolygonClipper.PolygonVertex;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.convexPolygonClipper.ScreenPolygon;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.boxPolygonClipper.BoxPolygonClipper;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.boxPolygonClipper.PolygonBox;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.boxPolygonClipper.PolygonClipOutcome;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.boxPolygonClipper.PolygonClipResult;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exact samples of small rasters. A sample is covered when its center, at
(x + 0.5, y + 0.5), is inside the polygon.
*/
class PolygonScanConverterTest
{
    private static final int WIDTH = 6;
    private static final int HEIGHT = 5;
    private static final RasterRectangle2D WHOLE = new RasterRectangle2D(0, 0, WIDTH - 1, HEIGHT - 1);

    /** A polygon in the plane z = zx x + zy y + z0, in raster coordinates. */
    private static ScreenPolygon polygonOf(double[] xy, double zx, double zy, double z0)
    {
        PolygonVertex[] vertices = new PolygonVertex[xy.length / 2];
        for ( int i = 0; i < vertices.length; i++ ) {
            double x = xy[2 * i];
            double y = xy[2 * i + 1];
            vertices[i] = new PolygonVertex(x, y, zx * x + zy * y + z0, 1, 0, 0, 0, 0, 0, 0, 0, 0);
        }
        return new ScreenPolygon(vertices.length, 0L, vertices);
    }

    private static Integer[] newSamples()
    {
        Integer[] samples = new Integer[WIDTH * HEIGHT];
        java.util.Arrays.fill(samples, 0);
        return samples;
    }

    private static long[] newDepth()
    {
        long[] depth = new long[WIDTH * HEIGHT];
        java.util.Arrays.fill(depth, PolygonScanConverter.MAXIMUM_DEPTH);
        return depth;
    }

    private static String scan(double[] xy, RasterRectangle2D window, boolean withDepth)
    {
        Integer[] samples = newSamples();
        long[] depth = newDepth();
        ScreenPolygon polygon = polygonOf(xy, 0, 0, 7);
        if ( withDepth ) {
            PolygonScanConverter.scanZ(samples, depth, WIDTH, 1, polygon, window);
        }
        else {
            PolygonScanConverter.scanFlat(samples, WIDTH, 1, polygon, window);
        }
        StringBuilder text = new StringBuilder();
        for ( int y = 0; y < HEIGHT; y++ ) {
            for ( int x = 0; x < WIDTH; x++ ) {
                boolean covered = samples[y * WIDTH + x] == 1;
                text.append(covered ? '#' : '.');
                if ( withDepth ) {
                    assertThat(depth[y * WIDTH + x]).as("%d, %d", x, y)
                        .isEqualTo(covered ? 7L : PolygonScanConverter.MAXIMUM_DEPTH);
                }
            }
            text.append('\n');
        }
        return text.toString();
    }

    /** The samples of a buffer as text, '.' for the background 0. */
    private static String textOf(PolygonVisibilityBuffer<Integer> buffer)
    {
        StringBuilder text = new StringBuilder();
        for ( int y = 0; y < buffer.getHeight(); y++ ) {
            for ( int x = 0; x < buffer.getWidth(); x++ ) {
                int sample = buffer.getSample(x, y);
                text.append(sample == 0 ? "." : String.valueOf(sample));
            }
            text.append('\n');
        }
        return text.toString();
    }

    private static void drawRectangle(PolygonVisibilityBuffer<Integer> buffer, double x0, double y0,
        double x1, double y1, double z, int value)
    {
        Vector3Dd[] vertices = {
            new Vector3Dd(x0, y0, z), new Vector3Dd(x1, y0, z), new Vector3Dd(x1, y1, z), new Vector3Dd(x0, y1, z)
        };
        buffer.drawPolygon(4, vertices, value);
    }

    @Test
    void given_polygonsInEitherOrder_when_scanned_then_theSamplesWithTheirCenterInsideAreCovered()
    {
        // 1. Arrange
        double[] rectangle = {1, 1, 4, 1, 4, 3, 1, 3};
        double[] reversed = {1, 3, 4, 3, 4, 1, 1, 1};
        double[] triangle = {0, 0, 4, 0, 0, 3};
        double[] reversedTriangle = {0, 3, 4, 0, 0, 0};
        double[] pentagon = {3, 0, 6, 2, 4.8, 5, 1.2, 5, 0, 2};
        double[] betweenRows = {0, 0.6, 6, 0.6, 6, 1.4, 0, 1.4};
        double[] betweenColumns = {0.6, 0, 1.4, 0, 1.4, 5, 0.6, 5};
        String empty = "......\n......\n......\n......\n......\n";

        for ( boolean withDepth : new boolean[] {false, true} ) {
            // Action / Assert
            String covered = "......\n.###..\n.###..\n......\n......\n";
            assertThat(scan(rectangle, WHOLE, withDepth)).isEqualTo(covered);
            assertThat(scan(reversed, WHOLE, withDepth)).isEqualTo(covered);
            // The hypotenuse is at x = 10/3, 2 and 2/3 of the centers of the rows
            String half = "###...\n##....\n#.....\n......\n......\n";
            assertThat(scan(triangle, WHOLE, withDepth)).isEqualTo(half);
            assertThat(scan(reversedTriangle, WHOLE, withDepth)).isEqualTo(half);
            // Its rows go from 2.25 to 3.75, 0.75 to 5.25, 0.2 to 5.8, 0.6 to 5.4 and 1 to 5
            assertThat(scan(pentagon, WHOLE, withDepth)).isEqualTo("..##..\n.####.\n######\n.####.\n.####.\n");
            assertThat(scan(betweenRows, WHOLE, withDepth)).isEqualTo(empty);
            assertThat(scan(betweenColumns, WHOLE, withDepth)).isEqualTo(empty);
        }
    }

    @Test
    void given_trianglesSharingAnEdge_when_scanned_then_eachSampleIsCoveredByOneOfThem()
    {
        // 1. Arrange: no center of a sample is on the shared edge
        double[] upper = {0, 0, 4, 0, 0, 3};
        double[] lower = {4, 0, 4, 3, 0, 3};

        for ( boolean withDepth : new boolean[] {false, true} ) {
            // Action
            String first = scan(upper, WHOLE, withDepth);
            String second = scan(lower, WHOLE, withDepth);

            // Assert
            for ( int y = 0; y < 3; y++ ) {
                for ( int x = 0; x < 4; x++ ) {
                    int i = y * (WIDTH + 1) + x;
                    assertThat(second.charAt(i)).as("%d, %d", x, y).isNotEqualTo(first.charAt(i));
                }
            }
        }
    }

    @Test
    void given_window_when_scanned_then_onlyItsSamplesAreCovered()
    {
        // 1. Arrange
        double[] large = {-10, -10, 20, -10, 20, 20, -10, 20};
        RasterRectangle2D window = new RasterRectangle2D(1, 2, 3, 3);

        for ( boolean withDepth : new boolean[] {false, true} ) {
            // Action / Assert
            assertThat(scan(large, window, withDepth)).isEqualTo("......\n......\n.###..\n.###..\n......\n");
        }
    }

    @Test
    void given_slantedPolygon_when_scannedWithDepth_then_theDepthIsTheOneOfThePlaneAtEachCenter()
    {
        // 1. Arrange
        Integer[] samples = newSamples();
        long[] depth = newDepth();
        double[] all = {0, 0, 6, 0, 6, 5, 0, 5};
        ScreenPolygon polygon = polygonOf(all, 100, 1000, 0);

        // Action
        PolygonScanConverter.scanZ(samples, depth, WIDTH, 1, polygon, WHOLE);

        // Assert
        for ( int y = 0; y < HEIGHT; y++ ) {
            for ( int x = 0; x < WIDTH; x++ ) {
                assertThat(depth[y * WIDTH + x]).as("%d, %d", x, y).isEqualTo(100L * x + 50 + 1000L * y + 500);
            }
        }
    }

    @Test
    void given_depthsOutOfRange_when_scannedWithDepth_then_theyAreClamped()
    {
        // 1. Arrange: from -200 at x = 0 to 400 at x = 6, and beyond the maximum
        double[] row = {0, 0, 6, 0, 6, 1, 0, 1};
        double maximum = (double)PolygonScanConverter.MAXIMUM_DEPTH;
        ScreenPolygon negative = polygonOf(row, 100, 0, -200);
        ScreenPolygon far = polygonOf(row, 0, 0, 2 * maximum);
        long[] expected = {0, 0, 50, 150, 250, 350};
        Integer[] samples = newSamples();
        long[] depth = newDepth();
        RasterRectangle2D window = new RasterRectangle2D(0, 0, WIDTH - 1, 0);

        // Action / Assert: at the depth of the background it is still drawn
        PolygonScanConverter.scanZ(samples, depth, WIDTH, 1, far, window);
        for ( int i = 0; i < WIDTH; i++ ) {
            assertThat(samples[i]).isEqualTo(1);
            assertThat(depth[i]).isEqualTo(PolygonScanConverter.MAXIMUM_DEPTH);
        }
        PolygonScanConverter.scanZ(samples, depth, WIDTH, 2, negative, window);
        for ( int i = 0; i < WIDTH; i++ ) {
            assertThat(samples[i]).isEqualTo(2);
            assertThat(depth[i]).as("%d", i).isEqualTo(expected[i]);
        }
    }

    @Test
    void given_quadAgainstBox_when_clipped_then_itIsInsidePartialOrOutsideAtEachPlane()
    {
        // 1. Arrange: a quad of the plane z = x that spans 8 units along each axis
        double[][] offsets = {{-4, -4, -4}, {4, -4, 4}, {4, 4, 4}, {-4, 4, -4}};
        PolygonBox box = new PolygonBox(0, 10, 20, 30, 40, 50);
        double[] center = {5, 25, 45};
        double[] low = {box.getMinX(), box.getMinY(), box.getMinZ()};
        double[] high = {box.getMaxX(), box.getMaxY(), box.getMaxZ()};

        for ( int axis = 0; axis < 3; axis++ ) {
            for ( int step = -2; step <= 2; step++ ) {
                double distance = step == 0 ? 0 : (step < 0 ? -1 : 1) * (step % 2 == 0 ? 20 : 5);
                PolygonVertex[] vertices = new PolygonVertex[4];
                for ( int i = 0; i < 4; i++ ) {
                    double[] p = new double[3];
                    for ( int k = 0; k < 3; k++ ) {
                        p[k] = center[k] + offsets[i][k] + (k == axis ? distance : 0);
                    }
                    // Homogeneous coordinates of w = 2
                    vertices[i] = new PolygonVertex(2 * p[0], 2 * p[1], 2 * p[2], 2, 0, 0, 0, 0, 0, 0, 0, 0);
                }
                long mask = ScreenPolygon.attributeBit(PolygonVertex.SX) |
                    ScreenPolygon.attributeBit(PolygonVertex.SY) | ScreenPolygon.attributeBit(PolygonVertex.SZ) |
                    ScreenPolygon.attributeBit(PolygonVertex.SW);

                // Action
                PolygonClipOutcome outcome =
                    BoxPolygonClipper.clipToBox(new ScreenPolygon(4, mask, vertices), box);

                // Assert
                if ( step == 0 ) {
                    assertThat(outcome.getResult()).isEqualTo(PolygonClipResult.POLY_CLIP_IN);
                    assertThat(outcome.getPolygon().getNumberOfVertices()).isEqualTo(4);
                    continue;
                }
                if ( step % 2 == 0 ) {
                    assertThat(outcome.getResult()).isEqualTo(PolygonClipResult.POLY_CLIP_OUT);
                    assertThat(outcome.getPolygon().getNumberOfVertices()).isEqualTo(0);
                    continue;
                }
                assertThat(outcome.getResult()).isEqualTo(PolygonClipResult.POLY_CLIP_PARTIAL);
                assertThat(outcome.getPolygon().getNumberOfVertices()).isEqualTo(4);
                double minimum = 1e9;
                double maximum = -1e9;
                for ( int i = 0; i < 4; i++ ) {
                    PolygonVertex v = outcome.getPolygon().getVertex(i);
                    double value = v.getCoord(axis) / v.getSw();
                    minimum = value < minimum ? value : minimum;
                    maximum = value > maximum ? value : maximum;
                }
                // The 4 units outside of the plane are cut
                assertThat(minimum).as("%d, %d", axis, step).isCloseTo(step < 0 ? low[axis] : high[axis] - 4, offset(1e-12));
                assertThat(maximum).as("%d, %d", axis, step).isCloseTo(step < 0 ? low[axis] + 4 : high[axis], offset(1e-12));
            }
        }
    }

    @Test
    void given_visibilityBuffer_when_polygonsAreDrawn_then_theNearestOneIsSeen()
    {
        // 1. Arrange: a raster unit is 0.25 of clip space
        PolygonVisibilityBuffer<Integer> withDepth = new PolygonVisibilityBuffer<>(8, 8, 0);
        PolygonVisibilityBuffer<Integer> withoutDepth = new PolygonVisibilityBuffer<>(8, 8, 0, false);

        // Action
        for ( int i = 0; i < 2; i++ ) {
            PolygonVisibilityBuffer<Integer> buffer = i == 0 ? withDepth : withoutDepth;
            drawRectangle(buffer, -0.5, -0.5, 0.5, 0.5, 0.0, 1);
            drawRectangle(buffer, 0.0, -0.25, 1.0, 0.25, 0.5, 2);
            drawRectangle(buffer, -1.0, 0.0, -0.25, 1.0, -0.5, 3);
        }

        // Assert
        assertThat(textOf(withDepth))
            .isEqualTo("........\n........\n..1111..\n..111122\n33311122\n333111..\n333.....\n333.....\n");
        assertThat(textOf(withoutDepth))
            .isEqualTo("........\n........\n..1111..\n..112222\n33312222\n333111..\n333.....\n333.....\n");

        // Action
        withDepth.clear();
        drawRectangle(withDepth, 0.5, 0.5, 1.0, 1.0, 0.9, 4);

        // Assert: the depth was cleared too
        assertThat(textOf(withDepth)).isEqualTo("........\n........\n........\n........\n........\n........\n......44\n......44\n");
    }

    @Test
    void given_polygonsThroughTheViewVolume_when_drawn_then_theyAreClippedToIt()
    {
        // 1. Arrange
        PolygonVisibilityBuffer<Integer> buffer = new PolygonVisibilityBuffer<>(4, 4, 0);
        PolygonVisibilityBuffer<Integer> outside = new PolygonVisibilityBuffer<>(4, 4, 0);

        // Action
        drawRectangle(buffer, -9.0, -9.0, 0.0, 0.0, 0.0, 1);
        drawRectangle(buffer, 0.5, 0.0, 9.0, 9.0, 0.0, 2);
        drawRectangle(outside, 1.5, -1.0, 3.0, 1.0, 0.0, 3);
        drawRectangle(outside, -1.0, -1.0, 1.0, 1.0, 1.5, 4);

        // Assert
        assertThat(textOf(buffer)).isEqualTo("11..\n11..\n...2\n...2\n");
        assertThat(textOf(outside)).isEqualTo("....\n....\n....\n....\n");
    }

    @Test
    void given_viewport_when_drawnAndCleared_then_theRestOfTheRasterIsKept()
    {
        // 1. Arrange
        PolygonVisibilityBuffer<Integer> buffer = new PolygonVisibilityBuffer<>(6, 5, 0);
        drawRectangle(buffer, -1, -1, 1, 1, 0, 1);

        // Action
        buffer.setViewport(1, 2, 4, 2);

        // Assert
        assertThat(buffer.getViewportWidth()).isEqualTo(4);
        assertThat(buffer.getViewportHeight()).isEqualTo(2);
        assertThat(buffer.getViewport().getMinX()).isEqualTo(1);
        assertThat(buffer.getViewport().getMaxY()).isEqualTo(3);

        // Action: the whole clip space is the viewport, and then its left half
        buffer.clear();
        drawRectangle(buffer, -1, -1, 0, 1, 0, 2);

        // Assert
        assertThat(textOf(buffer)).isEqualTo("111111\n111111\n122..1\n122..1\n111111\n");

        // Action: viewports that do not fit in the raster are ignored
        buffer.setViewport(-1, 0, 2, 2);
        buffer.setViewport(0, 0, 0, 2);
        buffer.setViewport(3, 0, 4, 2);
        buffer.setViewport(0, 4, 2, 2);

        // Assert
        assertThat(buffer.getViewport().getMinX()).isEqualTo(1);
        assertThat(buffer.getViewport().getMinY()).isEqualTo(2);
        assertThat(buffer.getViewport().getMaxX()).isEqualTo(4);
        assertThat(buffer.getViewport().getMaxY()).isEqualTo(3);
    }

    @Test
    void given_perspective_when_aFloorGoesBehindTheEye_then_itsVisiblePartIsDrawn()
    {
        // 1. Arrange: at a distance d a height y is seen at y / d
        PolygonVisibilityBuffer<Integer> buffer = new PolygonVisibilityBuffer<>(8, 8, 0);
        buffer.setTransform(new Matrix4x4d().frustumProjection(-1, 1, -1, 1, 1, 10));
        Vector3Dd[] floor = {
            new Vector3Dd(-10, -0.5, 5), new Vector3Dd(10, -0.5, 5), new Vector3Dd(10, -0.5, -5), new Vector3Dd(-10, -0.5, -5)
        };
        Vector3Dd[] behind = {new Vector3Dd(-1, -1, 5), new Vector3Dd(1, -1, 5), new Vector3Dd(0, 1, 5)};

        // Action
        buffer.drawPolygon(4, floor, 1);
        buffer.drawPolygon(3, behind, 2);

        // Assert: from -0.5 at the near plane to -0.1, the rows from 2 to 3.6
        assertThat(textOf(buffer)).isEqualTo("........\n........\n11111111\n11111111\n........\n........\n........\n........\n");
    }

    @Test
    void given_polygonsThatCanNotBeProjected_when_drawn_then_nothingIsDrawn()
    {
        // 1. Arrange: w = z, so the origin is the eye
        PolygonVisibilityBuffer<Integer> buffer = new PolygonVisibilityBuffer<>(4, 4, 0);
        Vector3Dd[] vertices = {
            new Vector3Dd(0, 0, 0), new Vector3Dd(0.9, 0, 1), new Vector3Dd(0.9, 0.9, 1), new Vector3Dd(0, 0.9, 1), new Vector3Dd(-0.9, 0.5, 1)
        };

        // Action: too few vertices, too many of them, and one at the eye
        buffer.drawPolygon(2, java.util.Arrays.copyOfRange(vertices, 1, 5), 1);
        buffer.drawPolygon(5, vertices, 1);
        buffer.setTransform(new Matrix4x4d().withVal(3, 2, 1).withVal(3, 3, 0));
        buffer.drawPolygon(3, vertices, 1);

        // Assert
        assertThat(textOf(buffer)).isEqualTo("....\n....\n....\n....\n");

        // Action: without that vertex it is drawn
        buffer.drawPolygon(3, java.util.Arrays.copyOfRange(vertices, 1, 5), 1);

        // Assert: the triangle (0.9, 0), (0.9, 0.9), (0, 0.9)
        assertThat(textOf(buffer)).isNotEqualTo("....\n....\n....\n....\n");
        assertThat(buffer.getSample(3, 3)).isEqualTo(1);
        assertThat(buffer.getSample(1, 1)).isEqualTo(0);
    }
}
