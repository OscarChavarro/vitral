#include <gtest/gtest.h>
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/common/color/ColorEquality.h"
#include "vsdk/toolkit/common/color/ColorRgba.h"
#include "vsdk/toolkit/media/palette/RGBAColorPalette.h"

static void expectColor(ColorRgba color, double r, double g, double b, double a)
{
    EXPECT_NEAR(color.getR(), r, 1.0e-12);
    EXPECT_NEAR(color.getG(), g, 1.0e-12);
    EXPECT_NEAR(color.getB(), b, 1.0e-12);
    EXPECT_NEAR(color.getA(), a, 1.0e-12);
}

class RGBAColorPaletteTest : public ::testing::Test {
  protected:
    RGBAColorPalette palette;
};

TEST_F(RGBAColorPaletteTest, given_colorsWithoutPositions_when_evalLinear_then_theyAreEquallySpaced) {
    struct Case {
        double t;
        double r;
        double g;
        double b;
        double a;
    };
    const Case cases[] = {
        {-1.0, 1.0, 0.0, 0.0, 0.0},
        {0.0, 1.0, 0.0, 0.0, 0.0},
        {0.25, 0.5, 0.5, 0.0, 0.5},
        {0.5, 0.0, 1.0, 0.0, 1.0},
        {0.75, 0.0, 0.5, 0.5, 0.75},
        {1.0, 0.0, 0.0, 1.0, 0.5},
        {2.0, 0.0, 0.0, 1.0, 0.5}};
    for ( const Case &testCase : cases ) {
        const double t = testCase.t;
        const double r = testCase.r;
        const double g = testCase.g;
        const double b = testCase.b;
        const double a = testCase.a;
        // 1. Arrange
        palette.init(0);
        palette.addColor(1, 0, 0, 0);
        palette.addColor(ColorRgba(0, 1, 0, 1));
        palette.addColor(0, 0, 1, 0.5);

        // Action
        const ColorRgba color = take(palette.evalLinear(t));

        // Assert
        EXPECT_FALSE(palette.hasPositions());
        expectColor(color, r, g, b, a);
    }
}

/// Two equal positions are a step from one color to the other
TEST_F(RGBAColorPaletteTest, given_positionedColors_when_evalLinear_then_theirIntervalIsUsed) {
    struct Case {
        double t;
        double red;
    };
    const Case cases[] = {
        {0.0, 0.0},
        {0.1, 0.25},
        {0.2, 0.5},
        {0.4, 1.0},
        {0.7, 0.25},
        {1.0, 0.0}};
    for ( const Case &testCase : cases ) {
        const double t = testCase.t;
        const double red = testCase.red;
        // 1. Arrange
        palette.init(0);
        palette.addColorAt(0.0, ColorRgba(0, 0, 0, 1));
        palette.addColorAt(0.4, ColorRgba(1, 0, 0, 1));
        palette.addColorAt(0.4, ColorRgba(0.5, 0, 0, 1));
        palette.addColorAt(1.0, ColorRgba(0, 0, 0, 1));

        // Action
        const ColorRgba color = take(palette.evalLinear(t));

        // Assert
        EXPECT_TRUE(palette.hasPositions());
        EXPECT_EQ(palette.getPositionAt(1), 0.4);
        expectColor(color, red, 0, 0, 1);
    }
}

TEST_F(RGBAColorPaletteTest, given_parameter_when_evalNearest_then_aStoredColorIsReturned) {
    struct Case {
        double t;
        double red;
    };
    const Case cases[] = {
        {-1.0, 0},
        {0.49, 0},
        {0.5, 1},
        {1.0, 1},
        {5.0, 1}};
    for ( const Case &testCase : cases ) {
        const double t = testCase.t;
        const double red = testCase.red;
        // 1. Arrange
        palette.init(0);
        palette.addColor(0, 0, 0, 1);
        palette.addColor(1, 0, 0, 1);

        // Action
        const ColorRgba color = take(palette.evalNearest(t));

        // Assert
        expectColor(color, red, 0, 0, 1);
    }
}

TEST_F(RGBAColorPaletteTest, given_emptyPalette_when_evaluated_then_defaultColorIsReturned) {
    // 1. Arrange
    const ColorRgba standard = ColorRgba();

    // Action
    const ColorRgba nearest = take(palette.evalNearest(0.5));
    const ColorRgba linear = take(palette.evalLinear(0.5));

    // Assert
    expectColor(nearest, standard.getR(), standard.getG(), standard.getB(), standard.getA());
    expectColor(linear, standard.getR(), standard.getG(), standard.getB(), standard.getA());
}

TEST_F(RGBAColorPaletteTest, given_oneColor_when_evaluated_then_itIsUsedEverywhere) {
    // 1. Arrange
    palette.addColor(0.1, 0.2, 0.3, 0.4);

    // Action / Assert
    expectColor(take(palette.evalLinear(0.7)), 0.1, 0.2, 0.3, 0.4);
    expectColor(take(palette.evalNearest(1.0)), 0.1, 0.2, 0.3, 0.4);
}

TEST_F(RGBAColorPaletteTest, given_paletteColors_when_theGivenOrReturnedObjectsChange_then_paletteIsNotAffected) {
    // 1. Arrange
    ColorRgba source = ColorRgba(0.1, 0.2, 0.3, 0.4);
    palette.init(1);
    palette.setColorAt(0, source);

    // Action
    source.setR(9);
    take(palette.getColorAt(0)).setR(9);
    take(palette.evalLinear(0)).setR(9);
    take(palette.evalNearest(0)).setR(9);

    // Assert
    expectColor(take(palette.getColorAt(0)), 0.1, 0.2, 0.3, 0.4);
    EXPECT_EQ(palette.size(), 1);
}

TEST_F(RGBAColorPaletteTest, given_indexOutOfRange_when_used_then_itIsIgnored) {
    // 1. Arrange
    palette.init(2);

    // Action
    palette.setColorAt(-1, ColorRgba(1, 1, 1, 1));
    palette.setColorAt(2, ColorRgba(1, 1, 1, 1));
    palette.setColorAt(-1, 1, 1, 1, 1);
    palette.setColorAt(2, 1, 1, 1, 1);
    palette.setColorAt(1, 0.5, 0.5, 0.5, 0.5);

    // Assert
    EXPECT_EQ(palette.size(), 2);
    EXPECT_EQ(palette.getColorAt(-1), nullptr);
    EXPECT_EQ(palette.getColorAt(2), nullptr);
    EXPECT_EQ(palette.getPositionAt(-1), 0);
    EXPECT_EQ(palette.getPositionAt(0), 0);
    expectColor(take(palette.getColorAt(1)), 0.5, 0.5, 0.5, 0.5);
}

TEST_F(RGBAColorPaletteTest, given_usedPalette_when_init_then_colorsAndPositionsAreForgotten) {
    // 1. Arrange
    palette.addColorAt(0.0, ColorRgba(1, 0, 0, 1));

    // Action
    palette.init(0);

    // Assert
    EXPECT_EQ(palette.size(), 0);
    EXPECT_FALSE(palette.hasPositions());
}
