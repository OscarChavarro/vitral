#include <gtest/gtest.h>

#include "vsdk/toolkit/render/dithering/ColorCube.h"

/*
The color cube is only in the C++ ports: it serves the backends with a
palette (indexed X11 visuals and VGA modes).
*/

TEST(ColorCubeTest, given_requestedLevels_when_created_then_theyAreClampedToTheValidRange)
{
    // 1. Arrange
    const ColorCube standard;
    const ColorCube clamped(1, 99, 6);

    // Assert
    EXPECT_EQ(5, standard.getRedLevels());
    EXPECT_EQ(9, standard.getGreenLevels());
    EXPECT_EQ(5, standard.getBlueLevels());
    EXPECT_EQ(5 * 9 * 5, standard.getSize());
    EXPECT_EQ(2, clamped.getRedLevels());
    EXPECT_EQ(+ColorCube::MAX_LEVELS, clamped.getGreenLevels());
    EXPECT_EQ(6, clamped.getBlueLevels());
}

TEST(ColorCubeTest, given_eachCell_when_itsColorIsSearched_then_theCellIsFound)
{
    // 1. Arrange
    const ColorCube cube(3, 4, 5);

    for ( int i = 0; i < cube.getSize(); i++ ) {
        // Action
        const int r = cube.getRed(i);
        const int g = cube.getGreen(i);
        const int b = cube.getBlue(i);

        // Assert
        EXPECT_EQ(i, cube.indexOf(r, g, b));
        EXPECT_EQ(i, (cube.getRedLevel(i) * 4 + cube.getGreenLevel(i)) * 5 + cube.getBlueLevel(i));
        EXPECT_EQ(cube.getRedLevel(i) * 255 / 2, r);
        EXPECT_EQ(cube.getGreenLevel(i) * 255 / 3, g);
        EXPECT_EQ(cube.getBlueLevel(i) * 255 / 4, b);
    }
}

TEST(ColorCubeTest, given_anyColor_when_searched_then_noOtherLevelIsNearerInAnyChannel)
{
    // 1. Arrange
    const ColorCube cube(4, 6, 2);

    for ( int value = 0; value < 256; value++ ) {
        // Action
        const int i = cube.indexOf(value, value, value);

        // Assert: at most at half the distance between two levels
        EXPECT_LE(abs(cube.getRed(i) - value), 255 / 3 / 2 + 1) << value;
        EXPECT_LE(abs(cube.getGreen(i) - value), 255 / 5 / 2 + 1) << value;
        EXPECT_LE(abs(cube.getBlue(i) - value), 255 / 2 + 1) << value;
    }
    EXPECT_EQ(0, cube.indexOf(-50, -1, 0));
    EXPECT_EQ(cube.getSize() - 1, cube.indexOf(300, 256, 255));
}

TEST(ColorCubeTest, given_flatColor_when_dithered_then_itsMeanIsKeptInEachBlockOf8x8)
{
    // 1. Arrange
    const ColorCube cube(2, 4, 3);
    const int color[3] = {100, 200, 30};
    double sum[3] = {0, 0, 0};

    // Action
    for ( unsigned y = 0; y < 8; y++ ) {
        for ( unsigned x = 0; x < 8; x++ ) {
            const int i = cube.indexOfDithered(color[0], color[1], color[2], x, y);
            sum[0] += cube.getRed(i);
            sum[1] += cube.getGreen(i);
            sum[2] += cube.getBlue(i);
        }
    }

    // Assert: the 64 thresholds give a precision of a 64th of a level
    EXPECT_NEAR(color[0], sum[0] / 64, 255.0 / 1 / 64 + 1);
    EXPECT_NEAR(color[1], sum[1] / 64, 255.0 / 3 / 64 + 1);
    EXPECT_NEAR(color[2], sum[2] / 64, 255.0 / 2 / 64 + 1);
    EXPECT_EQ(0, cube.indexOfDithered(0, 0, 0, 0, 0));
    EXPECT_EQ(cube.getSize() - 1, cube.indexOfDithered(255, 255, 255, 0, 0));
}
