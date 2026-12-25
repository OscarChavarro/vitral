#include <gtest/gtest.h>
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/common/color/ColorEquality.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"

static ColorRgb RED = ColorRgb(1, 0, 0);
static ColorRgb GREEN = ColorRgb(0, 1, 0);
static ColorRgb BLUE = ColorRgb(0, 0, 1);

class RGBColorPaletteTest : public ::testing::Test {
  protected:
    RGBColorPalette palette;

    void SetUp() override
    {
        palette.init(0);
        palette.addColor(&RED);
        palette.addColor(0, 1, 0);
        palette.addColor(&BLUE);
    }
};

TEST_F(RGBColorPaletteTest, GrayLevelsAreExact) {
    // 1. Arrange
    const RGBColorPalette palette;
    int i;

    for ( i = 0; i < 256; i++ ) {
        // Action
        ColorRgb *color = palette.getColorAt(i);

        // Assert
        EXPECT_EQ(color->r(), i / 255.0);
        EXPECT_EQ(color->g(), i / 255.0);
        EXPECT_EQ(color->b(), i / 255.0);
        delete color;
    }
}

TEST_F(RGBColorPaletteTest, SingleColorIsTheSameForEveryParameter) {
    // 1. Arrange
    RGBColorPalette palette;
    palette.init(1);
    palette.setColorAt(0, 0.25, 0.5, 0.75);

    // Action
    ColorRgb *first = palette.evalLinear(0.0);
    ColorRgb *last = palette.evalLinear(1.0);

    // Assert
    EXPECT_EQ(first->r(), 0.25);
    EXPECT_EQ(first->g(), 0.5);
    EXPECT_EQ(first->b(), 0.75);
    EXPECT_EQ(last->r(), 0.25);
    EXPECT_EQ(last->g(), 0.5);
    EXPECT_EQ(last->b(), 0.75);
    delete first;
    delete last;
}

TEST_F(RGBColorPaletteTest, SingleGrayLevelIsBlack) {
    // 1. Arrange
    RGBColorPalette palette;

    // Action
    palette.init(1);

    // Assert
    ColorRgb *color = palette.getColorAt(0);
    EXPECT_EQ(color->r(), 0.0);
    delete color;
}

TEST_F(RGBColorPaletteTest, given_newPalette_when_read_then_itIsAGrayScaleOf256Levels) {
    // Action
    RGBColorPalette gray;

    // Assert
    EXPECT_EQ(gray.size(), 256);
    for ( int i = 0; i < 256; i++ ) {
        const ColorRgb color = take(gray.getColorAt(i));
        EXPECT_NEAR(color.r(), i / 255.0, 1.0e-12);
        EXPECT_EQ(color.g(), color.r());
        EXPECT_EQ(color.b(), color.r());
    }
}

/// Each color covers the same part of [0, 1]
TEST_F(RGBColorPaletteTest, given_parameter_when_evalNearest_then_aStoredColorIsReturned) {
    struct Case {
        double t;
        int expected;
    };
    const Case cases[] = {
        {-1.0, 0},
        {0.0, 0},
        {0.3, 0},
        {0.34, 1},
        {0.66, 1},
        {0.67, 2},
        {1.0, 2},
        {9.0, 2}};
    for ( const Case &testCase : cases ) {
        const double t = testCase.t;
        const int expected = testCase.expected;
        // Action
        const ColorRgb color = take(palette.evalNearest(t));

        // Assert
        EXPECT_EQ(color, take(palette.getColorAt(expected)));
    }
}

TEST_F(RGBColorPaletteTest, given_parameter_when_evalLinear_then_neighborsAreInterpolated) {
    struct Case {
        double t;
        double r;
        double g;
        double b;
    };
    const Case cases[] = {
        {-1.0, 1.0, 0.0, 0.0},
        {0.0, 1.0, 0.0, 0.0},
        {0.25, 0.5, 0.5, 0.0},
        {0.5, 0.0, 1.0, 0.0},
        {0.875, 0.0, 0.25, 0.75},
        {1.0, 0.0, 0.0, 1.0},
        {2.0, 0.0, 0.0, 1.0}};
    for ( const Case &testCase : cases ) {
        const double t = testCase.t;
        const double r = testCase.r;
        const double g = testCase.g;
        const double b = testCase.b;
        // Action
        const ColorRgb color = take(palette.evalLinear(t));

        // Assert
        EXPECT_LT(color.distance(ColorRgb(r, g, b)), 1.0e-12);
    }
}

TEST_F(RGBColorPaletteTest, given_indexOutOfRange_when_used_then_itIsIgnored) {
    // Action
    palette.setColorAt(-1, &RED);
    palette.setColorAt(3, &RED);
    palette.setColorAt(-1, 1, 1, 1);
    palette.setColorAt(3, 1, 1, 1);

    // Assert
    EXPECT_EQ(palette.size(), 3);
    EXPECT_EQ(palette.getColorAt(-1), nullptr);
    EXPECT_EQ(palette.getColorAt(3), nullptr);
    EXPECT_EQ(take(palette.getColorAt(0)), RED);
    EXPECT_EQ(take(palette.getColorAt(1)), GREEN);
    EXPECT_EQ(take(palette.getColorAt(2)), BLUE);
}

TEST_F(RGBColorPaletteTest, given_validIndex_when_setColorAt_then_onlyThatColorChanges) {
    // Action
    palette.setColorAt(0, &GREEN);
    palette.setColorAt(2, 0.25, 0.5, 0.75);

    // Assert
    EXPECT_EQ(take(palette.getColorAt(0)), GREEN);
    EXPECT_EQ(take(palette.getColorAt(1)), GREEN);
    EXPECT_EQ(take(palette.getColorAt(2)), ColorRgb(0.25, 0.5, 0.75));
}

TEST_F(RGBColorPaletteTest, given_color_when_selectNearestIndexToRgb_then_distanceIsMinimum) {
    // Action / Assert
    EXPECT_EQ(palette.selectNearestIndexToRgb(ColorRgb(0.6, 0.5, 0.0)), 0);
    EXPECT_EQ(palette.selectNearestIndexToRgb(ColorRgb(0.5, 0.6, 0.1)), 1);
    EXPECT_EQ(palette.selectNearestIndexToRgb(ColorRgb(0.0, 0.0, 9.0)), 2);
}

TEST_F(RGBColorPaletteTest, given_coloredPalette_when_buildGrayLevelsTable_then_sizeIsKept) {
    // Action
    palette.buildGrayLevelsTable();

    // Assert
    EXPECT_EQ(palette.size(), 3);
    EXPECT_EQ(take(palette.getColorAt(0)), ColorRgb(0, 0, 0));
    EXPECT_EQ(take(palette.getColorAt(1)), ColorRgb(0.5, 0.5, 0.5));
    EXPECT_EQ(take(palette.getColorAt(2)), ColorRgb(1, 1, 1));
}
