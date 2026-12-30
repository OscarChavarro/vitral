#include <cmath>
#include <gtest/gtest.h>
#include <memory>
#include <vector>
#include "java/lang/String.h"
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/memoryManagement/CountingArrayAllocator.h"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"
#include "vsdk/toolkit/media/image/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/image/NormalMap.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

static void expectNormal(Vector3Dd *normal, double x, double y, double z) {
    ASSERT_TRUE(normal != nullptr);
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

const Vector3Dd UNIT_SCALE = Vector3Dd(1, 1, 1);

static void expectVector(Vector3Dd actual, Vector3Dd expected)
{
    EXPECT_NEAR(actual.subtract(expected).length(), 0.0, 1.0e-12);
}

/// Height field with the same slope everywhere, in gray levels per pixel
static void plane(IndexedColorImageUncompressed &image, int width, int height, int slopeX, int slopeY)
{
    image.init(width, height);
    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
            image.putPixel(x, y, (char)(100 + slopeX * x + slopeY * y));
        }
    }
}

static NormalMap mapOf(const std::vector<Vector3Dd> &normals)
{
    NormalMap map;
    map.init((int)normals.size(), 1);
    for ( size_t i = 0; i < normals.size(); i++ ) {
        map.putNormal((int)i, 0, normals[i]);
    }
    return map;
}

TEST(NormalMapTest, given_positionsOutOfTheMap_when_used_then_theyAreIgnored) {
    // 1. Arrange
    NormalMap map;
    map.init(2, 3);
    const Vector3Dd normal = Vector3Dd(1, 2, 3);
    map.putNormal(1, 2, normal);

    // Action
    map.putNormal(-1, 0, normal);
    map.putNormal(0, -1, normal);
    map.putNormal(2, 0, normal);
    map.putNormal(0, 3, normal);

    // Assert
    EXPECT_EQ(map.getNormal(-1, 0), nullptr);
    EXPECT_EQ(map.getNormal(0, -1), nullptr);
    EXPECT_EQ(map.getNormal(2, 0), nullptr);
    EXPECT_EQ(map.getNormal(0, 3), nullptr);
    EXPECT_EQ(take(map.getNormal(1, 2)), normal);
    EXPECT_EQ(take(map.getNormal(0, 0)), Vector3Dd());
    EXPECT_EQ(take(map.getNormal(1, 0)), Vector3Dd());
    EXPECT_EQ(take(map.getNormal(0, 2)), Vector3Dd());
}

TEST(NormalMapTest, given_negativeSize_when_init_then_itIsReported) {
    // Action / Assert
    EXPECT_FALSE(NormalMap().init(-1, 2));
}

/// The normal (i, j) of a 2 x 2 map is at (i / 2, j / 2), and the map is periodic
TEST(NormalMapTest, given_position_when_getNormal_then_neighborsAreWeighted) {
    struct Case {
        double x;
        double y;
        double expectedX;
        double expectedY;
    };
    const Case cases[] = {
        {0.0, 0.0, 0.0, 0.0},
        {0.5, 0.0, 1.0, 0.0},
        {0.0, 0.5, 0.0, 1.0},
        {0.25, 0.0, 0.5, 0.0},
        {0.75, 0.0, 0.5, 0.0},
        {0.25, 0.25, 0.5, 0.5},
        {0.5, 0.125, 1.0, 0.25},
        {-1.5, 2.5, 1.0, 1.0}};
    for ( const Case &testCase : cases ) {
        const double x = testCase.x;
        const double y = testCase.y;
        const double expectedX = testCase.expectedX;
        const double expectedY = testCase.expectedY;
        // 1. Arrange
        NormalMap map;
        map.init(2, 2);
        for ( int j = 0; j < 2; j++ ) {
            for ( int i = 0; i < 2; i++ ) {
                map.putNormal(i, j, Vector3Dd(i, j, 1));
            }
        }

        // Action
        const Vector3Dd normal = take(map.getNormalBiLinear(x, y));

        // Assert
        expectVector(normal, Vector3Dd(expectedX, expectedY, 1));
    }
}

/**
A plane of slope s along x has the normal (-s, 0, 1). The y axis of the
normals points up while the one of the image points down, so the second
slope has the opposite sign.
*/
TEST(NormalMapTest, given_planeHeights_when_importBumpMap_then_allNormalsAreTheOneOfThePlane) {
    struct Case {
        int slopeX;
        int slopeY;
        double scaleZ;
    };
    const Case cases[] = {
        {0, 0, 1.0},
        {10, 0, 1.0},
        {0, 10, 1.0},
        {-7, 5, 1.0},
        {10, 5, 0.5}};
    for ( const Case &testCase : cases ) {
        const int slopeX = testCase.slopeX;
        const int slopeY = testCase.slopeY;
        const double scaleZ = testCase.scaleZ;
        // 1. Arrange
        NormalMap map;
        const Vector3Dd scale = Vector3Dd(1, 1, scaleZ);
        const Vector3Dd expected =
            Vector3Dd(-slopeX / 255.0, slopeY / 255.0, scaleZ).normalized();

        // Action
        IndexedColorImageUncompressed image;
        plane(image, 6, 5, slopeX, slopeY);
        const Vector3Dd used = map.importBumpMap(&image, scale);

        // Assert
        EXPECT_EQ(used, scale);
        EXPECT_EQ(take(map.getBumpMapScale()), scale);
        for ( int y = 0; y < 5; y++ ) {
            for ( int x = 0; x < 6; x++ ) {
                expectVector(take(map.getNormal(x, y)), expected);
            }
        }
    }
}

TEST(NormalMapTest, given_invalidScale_when_importBumpMap_then_itFollowsTheImageProportions) {
    struct Case {
        int width;
        int height;
        double scaleX;
        double scaleY;
        double scaleZ;
        double expectedX;
        double expectedY;
    };
    const Case cases[] = {
        {8, 4, 0.0, 1.0, 1.0, 2.0, 1.0},
        {4, 8, 1.0, 0.0, 1.0, 1.0, 2.0},
        {5, 5, 1.0, 1.0, -1.0, 1.0, 1.0}};
    for ( const Case &testCase : cases ) {
        const int width = testCase.width;
        const int height = testCase.height;
        const double scaleX = testCase.scaleX;
        const double scaleY = testCase.scaleY;
        const double scaleZ = testCase.scaleZ;
        const double expectedX = testCase.expectedX;
        const double expectedY = testCase.expectedY;
        // 1. Arrange
        NormalMap map;

        // Action
        IndexedColorImageUncompressed image;
        plane(image, width, height, 1, 1);
        const Vector3Dd used = map.importBumpMap(&image, Vector3Dd(scaleX, scaleY, scaleZ));

        // Assert
        EXPECT_EQ(used, Vector3Dd(expectedX, expectedY, 1));
    }
}

/// Each component goes from [-1, 1] to [0, 255]
TEST(NormalMapTest, given_normals_when_exported_then_directionsAreColors) {
    // 1. Arrange
    NormalMap map = mapOf({Vector3Dd(0, 0, 5), Vector3Dd(2, 0, 0),
        Vector3Dd(-1, 0, 0), Vector3Dd(0, -3, 0)});
    const char *expected[] = {
        "<127, 127, 255>", "<255, 127, 127>", "<0, 127, 127>", "<127, 0, 127>"};

    // Action
    const std::unique_ptr<RGBImageUncompressed> imageHolder(map.exportToRgbImage());
    const RGBImageUncompressed &image = *imageHolder;

    // Assert
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_EQ(text(image.getPixel(i, 0)), expected[i]);
    }
}

/// C++ only. Each component goes from [-1, 1] to [1, 255], and 0 is 128
TEST(NormalMapTest, given_normals_when_exportedCentered_then_zeroIsTheMiddle) {
    // 1. Arrange
    NormalMap map = mapOf({Vector3Dd(0, 0, 5), Vector3Dd(2, 0, 0),
        Vector3Dd(-1, 0, 0), Vector3Dd(0, -3, 0), Vector3Dd(-1, 0, 1)});
    const char *expected[] = {
        "<128, 128, 255>", "<255, 128, 128>", "<1, 128, 128>", "<128, 1, 128>", "<38, 128, 217>"};

    // Action
    const std::unique_ptr<RGBImageUncompressed> image(
        map.exportToRgbImage(NormalMap::ColorEncoding::CENTERED));

    // Assert
    for ( int i = 0; i < 5; i++ ) {
        EXPECT_EQ(text(image->getPixel(i, 0)), expected[i]);
    }
}

/// The level is 1 - cos(angle with the z axis)
TEST(NormalMapTest, given_normals_when_gradientIsExported_then_levelGrowsWithTheInclination) {
    // 1. Arrange
    NormalMap map = mapOf({Vector3Dd(0, 0, 2), Vector3Dd(0, 3, 4),
        Vector3Dd(std::sqrt(3.0), 0, 1), Vector3Dd(1, 0, 0)});
    const double expected[] = {0, 0.2 * 255, 0.5 * 255, 255};

    // Action
    const std::unique_ptr<RGBImageUncompressed> imageHolder(map.exportToRgbImageGradient());
    const RGBImageUncompressed &image = *imageHolder;
    const std::unique_ptr<RGBAImageUncompressed> imageWithAlphaHolder(map.exportToRgbaImageGradient());
    const RGBAImageUncompressed &imageWithAlpha = *imageWithAlphaHolder;

    // Assert
    for ( int i = 0; i < 4; i++ ) {
        const RGBPixel pixel = take(image.getPixel(i, 0));
        EXPECT_NEAR((double)(pixel.getR() & 0xFF), expected[i], 1.0);
        EXPECT_EQ(pixel.getG(), pixel.getR());
        EXPECT_EQ(pixel.getB(), pixel.getR());
        EXPECT_EQ(text(imageWithAlpha.getPixelRgb(i, 0)), text(pixel));
    }
}

TEST(NormalMapTest, given_map_when_movedToOtherAllocator_then_normalsAreKept) {
    // 1. Arrange
    CountingArrayAllocator allocator;
    NormalMap map = mapOf({Vector3Dd(1, 2, 3), UNIT_SCALE});
    NormalMap empty;
    const ArrayAllocator *initialAllocator = map.getArrayAllocator();

    // Action
    map.setArrayAllocator(&allocator);
    empty.setArrayAllocator(&allocator);

    // Assert
    EXPECT_EQ(initialAllocator, HeapArrayAllocator::getInstance());
    EXPECT_EQ(allocator.getAllocations(), 1);
    EXPECT_EQ(allocator.getLastLength(), 6);
    EXPECT_EQ(take(map.getNormal(0, 0)), Vector3Dd(1, 2, 3));
    EXPECT_EQ(map.getSizeInBytes() - empty.getSizeInBytes(), 48);
}

TEST(NormalMapTest, given_imageWithoutInnerPixels_when_importBumpMap_then_mapIsFlat) {
    struct Case {
        int width;
        int height;
    };
    const Case cases[] = {
        {1, 1},
        {2, 2},
        {2, 5},
        {5, 2}};
    for ( const Case &testCase : cases ) {
        const int width = testCase.width;
        const int height = testCase.height;
        // 1. Arrange
        NormalMap map;

        // Action
        IndexedColorImageUncompressed image;
        plane(image, width, height, 10, 10);
        const Vector3Dd used = map.importBumpMap(&image, UNIT_SCALE);

        // Assert
        EXPECT_EQ(used, UNIT_SCALE);
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                expectVector(take(map.getNormal(x, y)), Vector3Dd(0, 0, 1));
            }
        }
    }
}

TEST(NormalMapTest, given_tinyNegativePosition_when_getNormal_then_itIsTheFirstOne) {
    // 1. Arrange
    NormalMap map = mapOf({Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0)});

    // Action
    const Vector3Dd normal = take(map.getNormalBiLinear(-1.0e-18, 0.0));

    // Assert
    expectVector(normal, Vector3Dd(1, 0, 0));
}

/// C++ only: the methods of Java that copy the map are those of `Object`
TEST(NormalMapTest, given_map_when_cloned_then_theCopyIsIndependent) {
    // 1. Arrange
    NormalMap map = mapOf({Vector3Dd(1, 2, 3), UNIT_SCALE});
    map.setBumpMapScale(Vector3Dd(2, 3, 4));

    // Action
    const std::unique_ptr<NormalMap> copy(map.clone());
    map.putNormal(0, 0, UNIT_SCALE);

    // Assert
    EXPECT_EQ(copy->getXSize(), map.getXSize());
    EXPECT_EQ(copy->getYSize(), map.getYSize());
    EXPECT_EQ(take(copy->getNormal(0, 0)), Vector3Dd(1, 2, 3));
    EXPECT_EQ(take(copy->getBumpMapScale()), Vector3Dd(2, 3, 4));
}

/// C++ only: the border that repeats
TEST(NormalMapTest, given_repeatedHeights_when_importBumpMap_then_bordersLookAtTheOtherSide) {
    // 1. Arrange
    const double slope = 3.0;
    const double diagonal = std::sqrt(1.0 + slope * slope);
    const Vector3Dd flat = Vector3Dd(0, 0, 1);
    const Vector3Dd up = Vector3Dd(-slope / diagonal, 0, 1 / diagonal);
    const Vector3Dd down = Vector3Dd(slope / diagonal, 0, 1 / diagonal);
    const Vector3Dd upInY = Vector3Dd(0, slope / diagonal, 1 / diagonal);
    const Vector3Dd downInY = Vector3Dd(0, -slope / diagonal, 1 / diagonal);
    // A line of height 1 in the first column, or in the first row
    const Vector3Dd expectedOfColumn[] = {flat, down, flat, up};
    const Vector3Dd expectedOfRow[] = {flat, downInY, flat, upInY};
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
    mapOfColumn.importBumpMap(&column, Vector3Dd(2 * slope, 2 * slope, 1), true);
    mapOfRow.importBumpMap(&row, Vector3Dd(2 * slope, 2 * slope, 1), true);

    // Assert
    for ( int y = 0; y < 4; y++ ) {
        for ( int x = 0; x < 4; x++ ) {
            expectVector(take(mapOfColumn.getNormal(x, y)), expectedOfColumn[x]);
            expectVector(take(mapOfRow.getNormal(x, y)), expectedOfRow[y]);
        }
    }
}

TEST(NormalMapTest, given_repeatedImageOfOnePixel_when_importBumpMap_then_mapIsFlat) {
    // 1. Arrange
    IndexedColorImageUncompressed image;
    plane(image, 1, 1, 0, 0);
    NormalMap map;

    // Action
    map.importBumpMap(&image, UNIT_SCALE, true);

    // Assert
    expectVector(take(map.getNormal(0, 0)), Vector3Dd(0, 0, 1));
}
