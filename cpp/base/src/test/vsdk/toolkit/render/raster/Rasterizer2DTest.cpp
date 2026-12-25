#include <gtest/gtest.h>

#include <string>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/render/raster/Rasterizer2D.h"

/*
C++ counterpart of Java's `Rasterizer2DTest`: exact pixels of small images.
A polygon covers the pixels whose integer coordinates are inside it, with its
left and top borders and without its right and bottom ones, so polygons that
share an edge cover each pixel once.
*/
namespace {

const RGBPixel RED((char)255, 0, 0);

/** The image as text, a row after another: '#' for the drawn pixels. */
std::string textOf(const RGBImageUncompressed& image)
{
    std::string text;
    for ( int y = 0; y < image.getYSize(); y++ ) {
        for ( int x = 0; x < image.getXSize(); x++ ) {
            RGBPixel p;
            image.getPixelRgb(x, y, &p);
            text += p.isBlack() ? '.' : '#';
        }
        text += '\n';
    }
    return text;
}

std::string lineOn(int width, int height, int x0, int y0, int x1, int y1)
{
    RGBImageUncompressed image;
    image.init(width, height);
    Rasterizer2D::drawLine(&image, x0, y0, x1, y1, RED);
    return textOf(image);
}

void addLoop(Polygon2D& polygon, const double* xy, int vertexCount)
{
    for ( int i = 0; i < vertexCount; i++ ) {
        polygon.addVertex(xy[2 * i], xy[2 * i + 1]);
    }
}

std::string fillOn(int width, int height, const double* xy, int vertexCount)
{
    RGBImageUncompressed image;
    image.init(width, height);
    Polygon2D polygon;
    addLoop(polygon, xy, vertexCount);
    Rasterizer2D::fillPolygon(&image, polygon, RED);
    return textOf(image);
}

}

TEST(Rasterizer2DTest, given_axisAlignedLines_when_drawnInBothDirections_then_bothEndsAreIncluded)
{
    // Action / Assert
    const std::string horizontal = "......\n.####.\n......\n";
    EXPECT_EQ(horizontal, lineOn(6, 3, 1, 1, 4, 1));
    EXPECT_EQ(horizontal, lineOn(6, 3, 4, 1, 1, 1));
    const std::string vertical = "...\n.#.\n.#.\n.#.\n...\n";
    EXPECT_EQ(vertical, lineOn(3, 5, 1, 1, 1, 3));
    EXPECT_EQ(vertical, lineOn(3, 5, 1, 3, 1, 1));
}

TEST(Rasterizer2DTest, given_slopedLines_when_drawnInBothDirections_then_onePixelPerStepOfTheLongestSide)
{
    // Action / Assert: the shallow line has y = x / 2, truncated
    const std::string shallow = "##...\n..##.\n....#\n";
    EXPECT_EQ(shallow, lineOn(5, 3, 0, 0, 4, 2));
    EXPECT_EQ(shallow, lineOn(5, 3, 4, 2, 0, 0));
    const std::string steep = "#..\n#..\n.#.\n.#.\n..#\n";
    EXPECT_EQ(steep, lineOn(3, 5, 0, 0, 2, 4));
    EXPECT_EQ(steep, lineOn(3, 5, 2, 4, 0, 0));
}

TEST(Rasterizer2DTest, given_linesThroughTheBorders_when_drawn_then_onlyTheirPixelsInTheImageAreSet)
{
    // Action / Assert
    EXPECT_EQ("....\n####\n....\n", lineOn(4, 3, -3, 1, 9, 1));
    EXPECT_EQ("....\n####\n....\n", lineOn(4, 3, 9, 1, -3, 1));
    EXPECT_EQ(".#.\n.#.\n", lineOn(3, 2, 1, -5, 1, 7));
    EXPECT_EQ(".#.\n.#.\n", lineOn(3, 2, 1, 7, 1, -5));
    EXPECT_EQ("...\n...\n", lineOn(3, 2, 3, 0, 3, 1));
    EXPECT_EQ("...\n...\n", lineOn(3, 2, 0, 2, 2, 2));
}

TEST(Rasterizer2DTest, given_squareContour_when_outlined_then_itIsClosedAndEmptyInside)
{
    // 1. Arrange
    RGBImageUncompressed image;
    image.init(6, 6);
    Polygon2D polygon;
    const double square[] = {1, 1, 4, 1, 4, 4, 1, 4};
    addLoop(polygon, square, 4);
    polygon.nextLoop();
    polygon.addVertex(5, 5);

    // Action
    Rasterizer2D::drawPolygon(&image, polygon, RED);

    // Assert: the contour of a single vertex has no edges
    EXPECT_EQ("......\n.####.\n.#..#.\n.#..#.\n.####.\n......\n", textOf(image));
}

TEST(Rasterizer2DTest, given_convexPolygons_when_filled_then_rightAndBottomBordersAreNotCovered)
{
    // 1. Arrange
    const double rectangle[] = {1, 1, 4, 1, 4, 3, 1, 3};
    const double clockwise[] = {1, 3, 4, 3, 4, 1, 1, 1};
    const double triangle[] = {0, 0, 4, 0, 0, 4};
    const double betweenPixels[] = {0.5, 0.5, 2.5, 0.5, 2.5, 2.5, 0.5, 2.5};
    const double thin[] = {0, 1.2, 4, 1.2, 4, 1.8, 0, 1.8};

    // Action / Assert
    const std::string covered = ".....\n.###.\n.###.\n.....\n";
    EXPECT_EQ(covered, fillOn(5, 4, rectangle, 4));
    EXPECT_EQ(covered, fillOn(5, 4, clockwise, 4));
    EXPECT_EQ("####\n###.\n##..\n#...\n", fillOn(4, 4, triangle, 3));
    EXPECT_EQ("....\n.##.\n.##.\n....\n", fillOn(4, 4, betweenPixels, 4));
    EXPECT_EQ("....\n....\n....\n", fillOn(4, 3, thin, 4));
}

TEST(Rasterizer2DTest, given_trianglesSharingAnEdge_when_filled_then_eachPixelIsCoveredByOneOfThem)
{
    // 1. Arrange: a rectangle of 9 x 7 pixels, split by each diagonal
    const double triangles[4][6] = {
        {0, 0, 9, 0, 9, 7}, {0, 0, 9, 7, 0, 7},
        {0, 0, 9, 0, 0, 7}, {9, 0, 9, 7, 0, 7}
    };

    for ( int split = 0; split < 4; split += 2 ) {
        // Action
        const std::string first = fillOn(9, 7, triangles[split], 3);
        const std::string second = fillOn(9, 7, triangles[split + 1], 3);

        // Assert
        for ( size_t i = 0; i < first.size(); i++ ) {
            if ( first[i] != '\n' ) {
                EXPECT_NE(first[i], second[i]) << "split " << split << ", pixel " << i;
            }
        }
    }
}

TEST(Rasterizer2DTest, given_concavePolygonAndHole_when_filled_then_theyAreFilledByTheEvenOddRule)
{
    // 1. Arrange
    const double u[] = {0, 0, 2, 0, 2, 2, 4, 2, 4, 0, 6, 0, 6, 4, 0, 4};
    RGBImageUncompressed image;
    image.init(6, 6);
    Polygon2D ring;
    const double outer[] = {0, 0, 6, 0, 6, 6, 0, 6};
    const double hole[] = {2, 2, 4, 2, 4, 4, 2, 4};
    addLoop(ring, outer, 4);
    ring.nextLoop();
    addLoop(ring, hole, 4);
    ring.nextLoop();
    ring.addVertex(3, 3);

    // Action
    Rasterizer2D::fillPolygon(&image, ring, RED);

    // Assert
    EXPECT_EQ("##..##\n##..##\n######\n######\n", fillOn(6, 4, u, 8));
    EXPECT_EQ("######\n######\n##..##\n##..##\n######\n######\n", textOf(image));
}

TEST(Rasterizer2DTest, given_polygonsOverTheBorders_when_filled_then_onlyTheirPixelsInTheImageAreSet)
{
    // 1. Arrange
    const double corner[] = {-3, -2, 3, -2, 3, 2, -3, 2};
    const double all[] = {-9, -9, 9, -9, 9, 9, -9, 9};
    const double left[] = {-5, 0, -1, 0, -1, 3, -5, 3};
    const double right[] = {5, 0, 8, 0, 8, 3, 5, 3};
    const double above[] = {0, -5, 4, -5, 4, -1, 0, -1};
    const double below[] = {0, 4, 4, 4, 4, 9, 0, 9};
    const double slanted[] = {-2, -2, 4, 4, -2, 4};
    const std::string empty = ".....\n.....\n.....\n";

    // Action / Assert
    EXPECT_EQ("###..\n###..\n.....\n", fillOn(5, 3, corner, 4));
    EXPECT_EQ("#####\n#####\n#####\n", fillOn(5, 3, all, 4));
    EXPECT_EQ(empty, fillOn(5, 3, left, 4));
    EXPECT_EQ(empty, fillOn(5, 3, right, 4));
    EXPECT_EQ(empty, fillOn(5, 3, above, 4));
    EXPECT_EQ(empty, fillOn(5, 3, below, 4));
    // The edge x = y is a right border: the row y has the pixels x < y
    EXPECT_EQ("...\n#..\n##.\n", fillOn(3, 3, slanted, 3));
}

TEST(Rasterizer2DTest, given_vertexColors_when_smoothFilled_then_eachPixelIsTheirMeanWeightedByNearness)
{
    // 1. Arrange: red on the left side and blue on the right one
    RGBImageUncompressed image;
    image.init(6, 6);
    Polygon2D polygon;
    polygon.addVertex(0, 0, 1, 0, 0);
    polygon.addVertex(4, 0, 0, 0, 1);
    polygon.addVertex(4, 4, 0, 0, 1);
    polygon.addVertex(0, 4, 1, 0, 0);

    // Action
    Rasterizer2D::fillSmoothPolygon(&image, polygon);

    // Assert
    RGBPixel p;
    for ( int y = 0; y < 6; y++ ) {
        int previousRed = 256;
        for ( int x = 0; x < 6; x++ ) {
            image.getPixelRgb(x, y, &p);
            if ( x >= 4 || y >= 4 ) {
                EXPECT_TRUE(p.isBlack()) << x << ", " << y;
                continue;
            }
            int red = p.getR() & 0xFF;
            int blue = p.getB() & 0xFF;
            EXPECT_LT(red, previousRed) << x << ", " << y;
            EXPECT_EQ(0, p.getG() & 0xFF);
            // The weights add one: truncation loses less than a level each
            EXPECT_GE(red + blue, 254) << x << ", " << y;
            EXPECT_LE(red + blue, 255) << x << ", " << y;
            previousRed = red;
        }
    }
    // The center is at the same distance of the four vertices
    image.getPixelRgb(2, 2, &p);
    EXPECT_EQ(127, p.getR() & 0xFF);
    EXPECT_EQ(127, p.getB() & 0xFF);
}

TEST(Rasterizer2DTest, given_colorsOutOfRange_when_smoothFilled_then_theyAreClampedToTheChannelRange)
{
    // 1. Arrange
    RGBImageUncompressed image;
    image.init(2, 2);
    Polygon2D polygon;
    polygon.addVertex(0, 0, 3, -1, 1);
    polygon.addVertex(2, 0, 3, -1, 1);
    polygon.addVertex(2, 2, 3, -1, 1);
    polygon.addVertex(0, 2, 3, -1, 1);

    // Action
    Rasterizer2D::fillSmoothPolygon(&image, polygon);

    // Assert
    RGBPixel p;
    image.getPixelRgb(1, 1, &p);
    EXPECT_EQ(255, p.getR() & 0xFF);
    EXPECT_EQ(0, p.getG() & 0xFF);
    EXPECT_GE(p.getB() & 0xFF, 254);
}

TEST(Rasterizer2DTest, given_calligraphicLines_when_exported_then_theUnitSquareIsTheWholeImageWithYUp)
{
    // 1. Arrange
    Calligraphic2DBuffer lines;
    lines.add2DLine(-1, -1, 1, 1);
    lines.add2DLine(-1, 1, 0, 1);
    RGBImageUncompressed image;
    image.init(5, 5);

    // Action
    Rasterizer2D::exportRgbImage(&lines, &image);

    // Assert
    EXPECT_EQ("###.#\n...#.\n..#..\n.#...\n#....\n", textOf(image));
    RGBPixel p;
    image.getPixelRgb(2, 2, &p);
    EXPECT_EQ(255, p.getR() & 0xFF);
    EXPECT_EQ(255, p.getG() & 0xFF);
    EXPECT_EQ(255, p.getB() & 0xFF);
}
