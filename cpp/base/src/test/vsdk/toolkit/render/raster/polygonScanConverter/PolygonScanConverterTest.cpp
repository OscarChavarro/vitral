#include <gtest/gtest.h>

#include <string>

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/boxPolygonClipper/BoxPolygonClipper.h"
#include "vsdk/toolkit/render/raster/polygonScanConverter/PolygonVisibilityBuffer.txx"

/*
C++ counterpart of Java's `PolygonScanConverterTest`: exact samples of small
rasters. A sample is covered when its center, at (x + 0.5, y + 0.5), is inside
the polygon.
*/
namespace {

const int WIDTH = 6;
const int HEIGHT = 5;
const RasterDepthValue MAXIMUM_DEPTH = PolygonScanConverter::MAXIMUM_DEPTH;
const RasterRectangle2D WHOLE(0, 0, WIDTH - 1, HEIGHT - 1);

/** A polygon in the plane z = zx x + zy y + z0, in raster coordinates. */
ScreenPolygon polygonOf(const double* xy, int vertexCount, double zx = 0, double zy = 0, double z0 = 0)
{
    PolygonVertex vertices[ScreenPolygon::MAXIMUM_SIDES_PER_POLYGON];
    for ( int i = 0; i < vertexCount; i++ ) {
        const double x = xy[2 * i];
        const double y = xy[2 * i + 1];
        vertices[i] = PolygonVertex(x, y, zx * x + zy * y + z0, 1, 0, 0, 0, 0, 0, 0, 0, 0);
    }
    return ScreenPolygon(vertexCount, 0UL, vertices);
}

std::string scan(const double* xy, int vertexCount, const RasterRectangle2D& window, bool withDepth)
{
    int samples[WIDTH * HEIGHT];
    RasterDepthValue depth[WIDTH * HEIGHT];
    for ( int i = 0; i < WIDTH * HEIGHT; i++ ) {
        samples[i] = 0;
        depth[i] = MAXIMUM_DEPTH;
    }
    const ScreenPolygon polygon = polygonOf(xy, vertexCount, 0, 0, 7);
    if ( withDepth ) {
        PolygonScanConverter::scanZ(samples, depth, WIDTH, 1, &polygon, &window);
    }
    else {
        PolygonScanConverter::scanFlat(samples, WIDTH, 1, &polygon, &window);
    }
    std::string text;
    for ( int y = 0; y < HEIGHT; y++ ) {
        for ( int x = 0; x < WIDTH; x++ ) {
            text += samples[y * WIDTH + x] == 1 ? '#' : '.';
            if ( withDepth ) {
                EXPECT_EQ(samples[y * WIDTH + x] == 1 ? 7UL : MAXIMUM_DEPTH,
                    depth[y * WIDTH + x]) << x << ", " << y;
            }
        }
        text += '\n';
    }
    return text;
}

/** The samples of a buffer as text, '.' for the background 0. */
std::string textOf(const PolygonVisibilityBuffer<int>& buffer)
{
    std::string text;
    for ( int y = 0; y < buffer.getHeight(); y++ ) {
        for ( int x = 0; x < buffer.getWidth(); x++ ) {
            const int sample = buffer.getSample(x, y);
            text += sample == 0 ? '.' : (char)('0' + sample);
        }
        text += '\n';
    }
    return text;
}

void drawRectangle(PolygonVisibilityBuffer<int>& buffer, double x0, double y0, double x1, double y1,
                   double z, int value)
{
    const Vector3Dd vertices[4] = {
        Vector3Dd(x0, y0, z), Vector3Dd(x1, y0, z), Vector3Dd(x1, y1, z), Vector3Dd(x0, y1, z)
    };
    buffer.drawPolygon(4, vertices, value);
}

}

TEST(PolygonScanConverterTest, given_polygonsInEitherOrder_when_scanned_then_theSamplesWithTheirCenterInsideAreCovered)
{
    // 1. Arrange
    const double rectangle[] = {1, 1, 4, 1, 4, 3, 1, 3};
    const double reversed[] = {1, 3, 4, 3, 4, 1, 1, 1};
    const double triangle[] = {0, 0, 4, 0, 0, 3};
    const double reversedTriangle[] = {0, 3, 4, 0, 0, 0};
    const double pentagon[] = {3, 0, 6, 2, 4.8, 5, 1.2, 5, 0, 2};
    const double betweenRows[] = {0, 0.6, 6, 0.6, 6, 1.4, 0, 1.4};
    const double betweenColumns[] = {0.6, 0, 1.4, 0, 1.4, 5, 0.6, 5};
    const std::string empty = "......\n......\n......\n......\n......\n";

    for ( int withDepth = 0; withDepth < 2; withDepth++ ) {
        // Action / Assert
        const std::string covered = "......\n.###..\n.###..\n......\n......\n";
        EXPECT_EQ(covered, scan(rectangle, 4, WHOLE, withDepth == 1));
        EXPECT_EQ(covered, scan(reversed, 4, WHOLE, withDepth == 1));
        // The hypotenuse is at x = 10/3, 2 and 2/3 of the centers of the rows
        const std::string half = "###...\n##....\n#.....\n......\n......\n";
        EXPECT_EQ(half, scan(triangle, 3, WHOLE, withDepth == 1));
        EXPECT_EQ(half, scan(reversedTriangle, 3, WHOLE, withDepth == 1));
        // Its rows go from 2.25 to 3.75, 0.75 to 5.25, 0.2 to 5.8, 0.6 to 5.4 and 1 to 5
        EXPECT_EQ("..##..\n.####.\n######\n.####.\n.####.\n", scan(pentagon, 5, WHOLE, withDepth == 1));
        EXPECT_EQ(empty, scan(betweenRows, 4, WHOLE, withDepth == 1));
        EXPECT_EQ(empty, scan(betweenColumns, 4, WHOLE, withDepth == 1));
    }
}

TEST(PolygonScanConverterTest, given_trianglesSharingAnEdge_when_scanned_then_eachSampleIsCoveredByOneOfThem)
{
    // 1. Arrange: no center of a sample is on the shared edge
    const double upper[] = {0, 0, 4, 0, 0, 3};
    const double lower[] = {4, 0, 4, 3, 0, 3};

    for ( int withDepth = 0; withDepth < 2; withDepth++ ) {
        // Action
        const std::string first = scan(upper, 3, WHOLE, withDepth == 1);
        const std::string second = scan(lower, 3, WHOLE, withDepth == 1);

        // Assert
        for ( int y = 0; y < 3; y++ ) {
            for ( int x = 0; x < 4; x++ ) {
                const int i = y * (WIDTH + 1) + x;
                EXPECT_NE(first[i], second[i]) << x << ", " << y;
            }
        }
    }
}

TEST(PolygonScanConverterTest, given_window_when_scanned_then_onlyItsSamplesAreCovered)
{
    // 1. Arrange
    const double large[] = {-10, -10, 20, -10, 20, 20, -10, 20};
    const RasterRectangle2D window(1, 2, 3, 3);

    for ( int withDepth = 0; withDepth < 2; withDepth++ ) {
        // Action / Assert
        EXPECT_EQ("......\n......\n.###..\n.###..\n......\n", scan(large, 4, window, withDepth == 1));
    }
}

TEST(PolygonScanConverterTest, given_slantedPolygon_when_scannedWithDepth_then_theDepthIsTheOneOfThePlaneAtEachCenter)
{
    // 1. Arrange
    int samples[WIDTH * HEIGHT];
    RasterDepthValue depth[WIDTH * HEIGHT];
    for ( int i = 0; i < WIDTH * HEIGHT; i++ ) {
        samples[i] = 0;
        depth[i] = MAXIMUM_DEPTH;
    }
    const double all[] = {0, 0, 6, 0, 6, 5, 0, 5};
    const ScreenPolygon polygon = polygonOf(all, 4, 100, 1000, 0);

    // Action
    PolygonScanConverter::scanZ(samples, depth, WIDTH, 1, &polygon, &WHOLE);

    // Assert
    for ( int y = 0; y < HEIGHT; y++ ) {
        for ( int x = 0; x < WIDTH; x++ ) {
            EXPECT_EQ(100UL * x + 50 + 1000UL * y + 500, depth[y * WIDTH + x]) << x << ", " << y;
        }
    }
}

TEST(PolygonScanConverterTest, given_depthsOutOfRange_when_scannedWithDepth_then_theyAreClamped)
{
    // 1. Arrange: from -200 at x = 0 to 400 at x = 6, and beyond the maximum
    const double row[] = {0, 0, 6, 0, 6, 1, 0, 1};
    const double maximum = static_cast<double>(MAXIMUM_DEPTH);
    const ScreenPolygon negative = polygonOf(row, 4, 100, 0, -200);
    const ScreenPolygon far = polygonOf(row, 4, 0, 0, 2 * maximum);
    const RasterDepthValue expected[WIDTH] = {0, 0, 50, 150, 250, 350};
    int samples[WIDTH] = {0, 0, 0, 0, 0, 0};
    RasterDepthValue depth[WIDTH];
    for ( int i = 0; i < WIDTH; i++ ) {
        depth[i] = MAXIMUM_DEPTH;
    }
    const RasterRectangle2D window(0, 0, WIDTH - 1, 0);

    // Action / Assert: at the depth of the background it is still drawn
    PolygonScanConverter::scanZ(samples, depth, WIDTH, 1, &far, &window);
    for ( int i = 0; i < WIDTH; i++ ) {
        EXPECT_EQ(1, samples[i]);
        EXPECT_EQ(MAXIMUM_DEPTH, depth[i]);
    }
    PolygonScanConverter::scanZ(samples, depth, WIDTH, 2, &negative, &window);
    for ( int i = 0; i < WIDTH; i++ ) {
        EXPECT_EQ(2, samples[i]);
        EXPECT_EQ(expected[i], depth[i]) << i;
    }
}

TEST(PolygonScanConverterTest, given_quadAgainstBox_when_clipped_then_itIsInsidePartialOrOutsideAtEachPlane)
{
    // 1. Arrange: a quad of the plane z = x that spans 8 units along each axis
    const double offsets[4][3] = {{-4, -4, -4}, {4, -4, 4}, {4, 4, 4}, {-4, 4, -4}};
    const PolygonBox box(0, 10, 20, 30, 40, 50);
    const double center[3] = {5, 25, 45};
    const double low[3] = {box.getMinX(), box.getMinY(), box.getMinZ()};
    const double high[3] = {box.getMaxX(), box.getMaxY(), box.getMaxZ()};

    for ( int axis = 0; axis < 3; axis++ ) {
        for ( int step = -2; step <= 2; step++ ) {
            const double distance = step == 0 ? 0 : (step < 0 ? -1 : 1) * (step % 2 == 0 ? 20 : 5);
            PolygonVertex vertices[4];
            for ( int i = 0; i < 4; i++ ) {
                double p[3];
                for ( int k = 0; k < 3; k++ ) {
                    p[k] = center[k] + offsets[i][k] + (k == axis ? distance : 0);
                }
                // Homogeneous coordinates of w = 2
                vertices[i] = PolygonVertex(2 * p[0], 2 * p[1], 2 * p[2], 2, 0, 0, 0, 0, 0, 0, 0, 0);
            }
            const unsigned long mask = ScreenPolygon::attributeBit(PolygonVertex::SX) |
                ScreenPolygon::attributeBit(PolygonVertex::SY) | ScreenPolygon::attributeBit(PolygonVertex::SZ) |
                ScreenPolygon::attributeBit(PolygonVertex::SW);

            // Action
            const PolygonClipOutcome outcome = BoxPolygonClipper::clipToBox(ScreenPolygon(4, mask, vertices), box);

            // Assert
            if ( step == 0 ) {
                EXPECT_EQ(POLY_CLIP_IN, outcome.getResult());
                EXPECT_EQ(4, outcome.getPolygon().getNumberOfVertices());
                continue;
            }
            if ( step % 2 == 0 ) {
                EXPECT_EQ(POLY_CLIP_OUT, outcome.getResult());
                EXPECT_EQ(0, outcome.getPolygon().getNumberOfVertices());
                continue;
            }
            ASSERT_EQ(POLY_CLIP_PARTIAL, outcome.getResult());
            ASSERT_EQ(4, outcome.getPolygon().getNumberOfVertices());
            double minimum = 1e9;
            double maximum = -1e9;
            for ( int i = 0; i < 4; i++ ) {
                const PolygonVertex& v = outcome.getPolygon().getVertex(i);
                const double value = v.getCoord(axis) / v.getSw();
                minimum = value < minimum ? value : minimum;
                maximum = value > maximum ? value : maximum;
            }
            // The 4 units outside of the plane are cut
            EXPECT_NEAR(step < 0 ? low[axis] : high[axis] - 4, minimum, 1e-12) << axis << ", " << step;
            EXPECT_NEAR(step < 0 ? low[axis] + 4 : high[axis], maximum, 1e-12) << axis << ", " << step;
        }
    }
}

TEST(PolygonScanConverterTest, given_visibilityBuffer_when_polygonsAreDrawn_then_theNearestOneIsSeen)
{
    // 1. Arrange: a raster unit is 0.25 of clip space
    PolygonVisibilityBuffer<int> withDepth(8, 8, 0);
    PolygonVisibilityBuffer<int> withoutDepth(8, 8, 0, false);

    // Action
    for ( int i = 0; i < 2; i++ ) {
        PolygonVisibilityBuffer<int>& buffer = i == 0 ? withDepth : withoutDepth;
        drawRectangle(buffer, -0.5, -0.5, 0.5, 0.5, 0.0, 1);
        drawRectangle(buffer, 0.0, -0.25, 1.0, 0.25, 0.5, 2);
        drawRectangle(buffer, -1.0, 0.0, -0.25, 1.0, -0.5, 3);
    }

    // Assert
    EXPECT_EQ("........\n........\n..1111..\n..111122\n33311122\n333111..\n333.....\n333.....\n",
        textOf(withDepth));
    EXPECT_EQ("........\n........\n..1111..\n..112222\n33312222\n333111..\n333.....\n333.....\n",
        textOf(withoutDepth));

    // Action
    withDepth.clear();
    drawRectangle(withDepth, 0.5, 0.5, 1.0, 1.0, 0.9, 4);

    // Assert: the depth was cleared too
    EXPECT_EQ("........\n........\n........\n........\n........\n........\n......44\n......44\n", textOf(withDepth));
}

TEST(PolygonScanConverterTest, given_polygonsThroughTheViewVolume_when_drawn_then_theyAreClippedToIt)
{
    // 1. Arrange
    PolygonVisibilityBuffer<int> buffer(4, 4, 0);
    PolygonVisibilityBuffer<int> outside(4, 4, 0);

    // Action
    drawRectangle(buffer, -9.0, -9.0, 0.0, 0.0, 0.0, 1);
    drawRectangle(buffer, 0.5, 0.0, 9.0, 9.0, 0.0, 2);
    drawRectangle(outside, 1.5, -1.0, 3.0, 1.0, 0.0, 3);
    drawRectangle(outside, -1.0, -1.0, 1.0, 1.0, 1.5, 4);

    // Assert
    EXPECT_EQ("11..\n11..\n...2\n...2\n", textOf(buffer));
    EXPECT_EQ("....\n....\n....\n....\n", textOf(outside));
}

TEST(PolygonScanConverterTest, given_viewport_when_drawnAndCleared_then_theRestOfTheRasterIsKept)
{
    // 1. Arrange
    PolygonVisibilityBuffer<int> buffer(6, 5, 0);
    drawRectangle(buffer, -1, -1, 1, 1, 0, 1);

    // Action
    buffer.setViewport(1, 2, 4, 2);

    // Assert
    EXPECT_EQ(4, buffer.getViewportWidth());
    EXPECT_EQ(2, buffer.getViewportHeight());
    EXPECT_EQ(1, buffer.getViewport().getMinX());
    EXPECT_EQ(3, buffer.getViewport().getMaxY());

    // Action: the whole clip space is the viewport, and then its left half
    buffer.clear();
    drawRectangle(buffer, -1, -1, 0, 1, 0, 2);

    // Assert
    EXPECT_EQ("111111\n111111\n122..1\n122..1\n111111\n", textOf(buffer));

    // Action: viewports that do not fit in the raster are ignored
    buffer.setViewport(-1, 0, 2, 2);
    buffer.setViewport(0, 0, 0, 2);
    buffer.setViewport(3, 0, 4, 2);
    buffer.setViewport(0, 4, 2, 2);

    // Assert
    EXPECT_EQ(1, buffer.getViewport().getMinX());
    EXPECT_EQ(2, buffer.getViewport().getMinY());
    EXPECT_EQ(4, buffer.getViewport().getMaxX());
    EXPECT_EQ(3, buffer.getViewport().getMaxY());
}

TEST(PolygonScanConverterTest, given_perspective_when_aFloorGoesBehindTheEye_then_itsVisiblePartIsDrawn)
{
    // 1. Arrange: at a distance d a height y is seen at y / d
    PolygonVisibilityBuffer<int> buffer(8, 8, 0);
    buffer.setTransform(Matrix4x4d().frustumProjection(-1, 1, -1, 1, 1, 10));
    const Vector3Dd floor[4] = {
        Vector3Dd(-10, -0.5, 5), Vector3Dd(10, -0.5, 5), Vector3Dd(10, -0.5, -5), Vector3Dd(-10, -0.5, -5)
    };
    const Vector3Dd behind[3] = {Vector3Dd(-1, -1, 5), Vector3Dd(1, -1, 5), Vector3Dd(0, 1, 5)};

    // Action
    buffer.drawPolygon(4, floor, 1);
    buffer.drawPolygon(3, behind, 2);

    // Assert: from -0.5 at the near plane to -0.1, the rows from 2 to 3.6
    EXPECT_EQ("........\n........\n11111111\n11111111\n........\n........\n........\n........\n", textOf(buffer));
}

TEST(PolygonScanConverterTest, given_polygonsThatCanNotBeProjected_when_drawn_then_nothingIsDrawn)
{
    // 1. Arrange: w = z, so the origin is the eye
    PolygonVisibilityBuffer<int> buffer(4, 4, 0);
    const Vector3Dd vertices[5] = {
        Vector3Dd(0, 0, 0), Vector3Dd(0.9, 0, 1), Vector3Dd(0.9, 0.9, 1), Vector3Dd(0, 0.9, 1), Vector3Dd(-0.9, 0.5, 1)
    };

    // Action: too few vertices, too many of them, and one at the eye
    buffer.drawPolygon(2, vertices + 1, 1);
    buffer.drawPolygon(5, vertices, 1);
    buffer.setTransform(Matrix4x4d().withVal(3, 2, 1).withVal(3, 3, 0));
    buffer.drawPolygon(3, vertices, 1);

    // Assert
    EXPECT_EQ("....\n....\n....\n....\n", textOf(buffer));

    // Action: without that vertex it is drawn
    buffer.drawPolygon(3, vertices + 1, 1);

    // Assert: the triangle (0.9, 0), (0.9, 0.9), (0, 0.9)
    EXPECT_NE("....\n....\n....\n....\n", textOf(buffer));
    EXPECT_EQ(1, buffer.getSample(3, 3));
    EXPECT_EQ(0, buffer.getSample(1, 1));
}
