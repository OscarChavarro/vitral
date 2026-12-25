#include <gtest/gtest.h>
#include "vsdk/toolkit/common/color/ColorEquality.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/palette/GrayScalePalette.h"

TEST(GrayScalePaletteTest, EveryLevelIsItsOwnNearestColor) {
    // 1. Arrange
    GrayScalePalette palette;
    int i;

    for ( i = 0; i < 256; i++ ) {
        ColorRgb *color = palette.getColorAt(i);

        // Action
        const int index = palette.selectNearestIndexToRgb(*color);

        // Assert
        EXPECT_EQ(index, i);
        delete color;
    }
}

/// The middle of two levels may go to any of them
TEST(GrayScalePaletteTest, given_color_when_selectNearestIndexToRgb_then_itsAverageLevelIsUsed) {
    struct Case {
        double r;
        double g;
        double b;
        double expected;
    };
    const Case cases[] = {
        {0.0, 0.0, 0.0, 0.0},
        {1.0, 1.0, 1.0, 255.0},
        {1.0, 0.5, 0.0, 127.5},
        {0.25, 0.0, 0.5, 63.75},
        {-3.0, 0.0, 0.0, 0.0},
        {4.0, 1.0, 1.0, 255.0}};
    for ( const Case &testCase : cases ) {
        const double r = testCase.r;
        const double g = testCase.g;
        const double b = testCase.b;
        const double expected = testCase.expected;
        // 1. Arrange
        GrayScalePalette palette;

        // Action
        const int index = palette.selectNearestIndexToRgb(ColorRgb(r, g, b));

        // Assert
        EXPECT_NEAR((double)index, expected, 1.0);
    }
}

/**
Once a color changes the palette is not a pure gray scale, and its colors
have to be compared.
*/
TEST(GrayScalePaletteTest, given_modifiedPalette_when_selectNearestIndexToRgb_then_newColorIsFound) {
    for ( const int operation : {0, 1, 2, 3} ) {
        // 1. Arrange
        GrayScalePalette palette;
        ColorRgb red = ColorRgb(1, 0, 0);

        // Action
        switch ( operation ) {
            case 0:
                palette.setColorAt(7, &red);
                break;
            case 1:
                palette.setColorAt(7, 1, 0, 0);
                break;
            case 2:
                palette.addColor(&red);
                break;
            default:
                palette.addColor(1, 0, 0);
                break;
        }

        // Assert
        EXPECT_EQ(palette.selectNearestIndexToRgb(red), operation < 2 ? 7 : 256);
        EXPECT_EQ(palette.selectNearestIndexToRgb(ColorRgb(1, 1, 1)), 255);
    }
}

TEST(GrayScalePaletteTest, given_smallerScale_when_selectNearestIndexToRgb_then_levelsFollowItsSize) {
    // 1. Arrange
    GrayScalePalette palette;
    palette.init(5);

    // Action
    const int index = palette.selectNearestIndexToRgb(ColorRgb(0.75, 0.75, 0.75));

    // Assert
    EXPECT_EQ(index, 3);
}
