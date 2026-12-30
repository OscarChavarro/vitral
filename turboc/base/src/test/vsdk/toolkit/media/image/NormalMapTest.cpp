#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/image/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/image/NormalMap.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include <math.h>

static void expectNormal(Vector3Dd *normal, double x, double y, double z) {
    ASSERT_TRUE(normal != NULL);
    EXPECT_NEAR(normal->x(), x, 1.0e-12);
    EXPECT_NEAR(normal->y(), y, 1.0e-12);
    EXPECT_NEAR(normal->z(), z, 1.0e-12);
    delete normal;
}

TEST(NormalMapTest, ImageWithoutInnerPixelsGivesAFlatMap) {
    // 1. Arrange
    const int sizes[][2] = {{1, 1}, {2, 2}, {2, 5}, {5, 2}};
    int k;
    int x;
    int y;

    for ( k = 0; k < 4; k++ ) {
        IndexedColorImageUncompressed heights;
        heights.init(sizes[k][0], sizes[k][1]);
        for ( y = 0; y < sizes[k][1]; y++ ) {
            for ( x = 0; x < sizes[k][0]; x++ ) {
                heights.putPixel(x, y, (char)(10 * x + 10 * y));
            }
        }
        NormalMap map;

        // Action
        map.importBumpMap(&heights, Vector3Dd(1, 1, 1));

        // Assert
        for ( y = 0; y < sizes[k][1]; y++ ) {
            for ( x = 0; x < sizes[k][0]; x++ ) {
                expectNormal(map.getNormal(x, y), 0, 0, 1);
            }
        }
    }
}

TEST(NormalMapTest, BiLinearNormalAtATinyNegativePositionIsTheFirstOne) {
    // 1. Arrange
    NormalMap map;
    map.init(2, 1);
    map.putNormal(0, 0, Vector3Dd(1, 0, 0));
    map.putNormal(1, 0, Vector3Dd(0, 1, 0));

    // Action / Assert
    expectNormal(map.getNormalBiLinear(-1.0e-18, 0.0), 1, 0, 0);
}

/// Each component goes from [-1, 1] to [1, 255], and 0 is 128
TEST(NormalMapTest, given_normals_when_exportedCentered_then_zeroIsTheMiddle)
{
    // 1. Arrange
    const double normals[5][3] = {{0, 0, 5}, {2, 0, 0}, {-1, 0, 0}, {0, -3, 0}, {-1, 0, 1}};
    const int expected[5][3] = {{128, 128, 255}, {255, 128, 128}, {1, 128, 128}, {128, 1, 128}, {38, 128, 217}};
    NormalMap map;
    int i;
    map.init(5, 1);
    for ( i = 0; i < 5; i++ ) {
        map.putNormal(i, 0, Vector3Dd(normals[i][0], normals[i][1], normals[i][2]));
    }

    // Action
    /// OWN: deleted at the end of the test.
    RGBImageUncompressed *image = map.exportToRgbImage(NormalMap::CENTERED);
    /// OWN: deleted at the end of the test.
    RGBImageUncompressed *full = map.exportToRgbImage();

    // Assert
    for ( i = 0; i < 5; i++ ) {
        RGBPixel pixel;
        image->getPixelRgb(i, 0, &pixel);
        EXPECT_EQ(expected[i][0], (int)(unsigned char)pixel.getR());
        EXPECT_EQ(expected[i][1], (int)(unsigned char)pixel.getG());
        EXPECT_EQ(expected[i][2], (int)(unsigned char)pixel.getB());
    }
    EXPECT_EQ(127, (int)(unsigned char)full->getRawImageDirectBuffer()[0]);
    delete full;
    delete image;
}

/// The border that repeats
TEST(NormalMapTest, given_repeatedHeights_when_importBumpMap_then_bordersLookAtTheOtherSide)
{
    // 1. Arrange
    // A line of height 1 in the first column, or in the first row
    const double slope = 3.0;
    const double diagonal = sqrt(1.0 + slope * slope);
    const double slopes[4] = {0, slope, 0, -slope};
    const double lengths[4] = {1, diagonal, 1, diagonal};
    IndexedColorImageUncompressed column;
    IndexedColorImageUncompressed row;
    column.init(4, 4);
    row.init(4, 4);
    for ( int i = 0; i < 4; i++ ) {
        column.putPixel(0, i, (char)255);
        row.putPixel(i, 0, (char)255);
    }
    NormalMap mapOfColumn;
    NormalMap mapOfRow;

    // Action
    mapOfColumn.importBumpMap(&column, Vector3Dd(2 * slope, 2 * slope, 1), TRUE);
    mapOfRow.importBumpMap(&row, Vector3Dd(2 * slope, 2 * slope, 1), TRUE);

    // Assert
    for ( int y = 0; y < 4; y++ ) {
        for ( int x = 0; x < 4; x++ ) {
            expectNormal(mapOfColumn.getNormal(x, y), slopes[x] / lengths[x], 0, 1 / lengths[x]);
            expectNormal(mapOfRow.getNormal(x, y), 0, -slopes[y] / lengths[y], 1 / lengths[y]);
        }
    }
}

TEST(NormalMapTest, given_repeatedImageOfOnePixel_when_importBumpMap_then_mapIsFlat)
{
    // 1. Arrange
    IndexedColorImageUncompressed image;
    image.init(1, 1);
    NormalMap map;

    // Action
    map.importBumpMap(&image, Vector3Dd(1, 1, 1), TRUE);

    // Assert
    expectNormal(map.getNormal(0, 0), 0, 0, 1);
}

VITRAL_TEST_MAIN()
