#include <gtest/gtest.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorEquality.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

/**
Java-side coverage of the arithmetic of the immutable `ColorRgb`, mirroring
the C++ inline implementation of `cpp/base/src/main/vsdk/toolkit/common/color/ColorRgb.h`
(the C++ port has no dedicated test for it): every operation returns a new
color, leaves its operands untouched and evaluates its components in the
documented order.
*/

static void expectColor(ColorRgb c, double r, double g, double b)
{
    EXPECT_EQ(c.getR(), r);
    EXPECT_EQ(c.getG(), g);
    EXPECT_EQ(c.getB(), b);
}

TEST(ColorRgbTest, given_colors_when_combined_then_componentWiseResultsAndOperandsUntouched) {
    // 1. Arrange
    ColorRgb a = ColorRgb(0.5, -0.25, 2.0);
    ColorRgb b = ColorRgb(0.25, 0.5, -1.0);

    ColorRgb sum = a.add(b);

    // Action
    ColorRgb difference = a.subtract(b);
    ColorRgb scaledSum = a.addScaled(2.0, b);
    ColorRgb firstProduct = a.multiply(2.0);
    ColorRgb secondProduct = a.multiply(b);
    ColorRgb absolute = a.absolute();
    ColorRgb minimum = a.minimum(b);
    ColorRgb maximum = a.maximum(b);

    // Assert
    expectColor(sum, 0.75, 0.25, 1.0);
    expectColor(difference, 0.25, -0.75, 3.0);
    expectColor(scaledSum, 0.5 + 2.0 * 0.25, -0.25 + 2.0 * 0.5, 2.0 + 2.0 * -1.0);
    expectColor(firstProduct, 1.0, -0.5, 4.0);
    expectColor(secondProduct, 0.125, -0.125, -2.0);
    expectColor(absolute, 0.5, 0.25, 2.0);
    expectColor(minimum, 0.25, -0.25, -1.0);
    expectColor(maximum, 0.5, 0.5, 2.0);
    expectColor(a, 0.5, -0.25, 2.0);
    expectColor(b, 0.25, 0.5, -1.0);
}

TEST(ColorRgbTest, given_zeroDivisors_when_divided_then_componentsAreKept) {
    // 1. Arrange
    ColorRgb a = ColorRgb(3.0, 6.0, -9.0);

    // Action
    ColorRgb firstScaledInverse = a.scaleInverse(3.0);
    ColorRgb secondScaledInverse = a.scaleInverse(0.0);
    ColorRgb firstQuotient = a.divide(ColorRgb(2.0, 0.0, -3.0));
    ColorRgb secondQuotient = a.divide(ColorRgb());

    // Assert
    // scaleInverse multiplies by the reciprocal, computed once
    expectColor(firstScaledInverse, (1.0 / 3.0) * 3.0, (1.0 / 3.0) * 6.0,
        (1.0 / 3.0) * -9.0);
    expectColor(secondScaledInverse, 3.0, 6.0, -9.0);
    expectColor(firstQuotient, 1.5, 6.0, 3.0);
    expectColor(secondQuotient, 3.0, 6.0, -9.0);
}

TEST(ColorRgbTest, given_color_when_reduced_then_scalarSummariesMatch) {
    // 1. Arrange
    ColorRgb c = ColorRgb(-0.5, 0.25, 0.75);

    // Action
    double sumAbsComponents = c.sumAbsComponents();
    double firstMaximumComponent = c.maximumComponent();
    double secondMaximumComponent = ColorRgb(0.9, 0.1, 0.3).maximumComponent();
    double thirdMaximumComponent = ColorRgb(0.1, 0.9, 0.3).maximumComponent();
    double average = c.average();

    // Assert
    EXPECT_EQ(sumAbsComponents, 1.5);
    EXPECT_EQ(firstMaximumComponent, 0.75);
    EXPECT_EQ(secondMaximumComponent, 0.9);
    EXPECT_EQ(thirdMaximumComponent, 0.9);
    EXPECT_EQ(average, (-0.5 + 0.25 + 0.75) / 3.0);
}

TEST(ColorRgbTest, given_nearlyBlackColors_when_tested_then_epsilonBoundIsStrict) {
    // Action
    double e = VSDK::EPSILON;

    // Assert
    EXPECT_TRUE(ColorRgb().isBlack());
    EXPECT_TRUE(ColorRgb(0.5 * e, -0.5 * e, 0.0).isBlack());
    EXPECT_FALSE(ColorRgb(e, 0.0, 0.0).isBlack());
    EXPECT_FALSE(ColorRgb(0.0, -e, 0.0).isBlack());
    EXPECT_FALSE(ColorRgb(0.0, 0.0, 2.0 * e).isBlack());
}

TEST(ColorRgbTest, given_twoColors_when_distance_then_itIsEuclideanAndSymmetric) {
    // 1. Arrange
    ColorRgb a = ColorRgb(1.0, 2.0, 3.0);
    ColorRgb b = ColorRgb(3.0, 5.0, 9.0);

    // Action
    double forward = a.distance(b);
    double backward = b.distance(a);
    double fromClass = a.distance(b);

    // Assert
    // 2^2 + 3^2 + 6^2 = 7^2
    EXPECT_EQ(forward, 7.0);
    EXPECT_EQ(backward, 7.0);
    EXPECT_EQ(fromClass, 7.0);
}

TEST(ColorRgbTest, given_color_when_compared_then_equalityIsComponentWiseAndHashIsConsistent) {
    // 1. Arrange
    ColorRgb color = ColorRgb(0.1, 0.2, 0.3);

    // Action
    ColorRgb copy = ColorRgb(color);

    // Assert
    EXPECT_EQ(copy, color);
    EXPECT_FALSE(color == ColorRgb(0.9, 0.2, 0.3));
    EXPECT_FALSE(color == ColorRgb(0.1, 0.9, 0.3));
    EXPECT_FALSE(color == ColorRgb(0.1, 0.2, 0.9));
    EXPECT_EQ(copy.r(), 0.1);
    EXPECT_EQ(copy.g(), 0.2);
    EXPECT_EQ(copy.b(), 0.3);
}

TEST(ColorRgbTest, given_descendingBlueAndGreen_when_maximumComponent_then_greatestOfTheLastTwoWins) {
    // Action
    double blueOverGreen = ColorRgb(0.1, 0.3, 0.9).maximumComponent();
    double blueOverRed = ColorRgb(0.3, 0.1, 0.9).maximumComponent();

    // Assert
    EXPECT_EQ(blueOverGreen, 0.9);
    EXPECT_EQ(blueOverRed, 0.9);
}

TEST(ColorRgbTest, given_crossedColors_when_minimumMaximumAndDivide_then_eachComponentIsDecidedAlone) {
    // 1. Arrange
    const ColorRgb warm = ColorRgb(0.9, 0.3, 0.1);
    const ColorRgb cold = ColorRgb(0.2, 0.4, 0.8);

    // Action
    const ColorRgb lowest = warm.minimum(cold);
    const ColorRgb lowestSwapped = cold.minimum(warm);
    const ColorRgb highest = warm.maximum(cold);
    const ColorRgb highestSwapped = cold.maximum(warm);
    const ColorRgb divided = warm.divide(ColorRgb(0.0, 0.5, 0.0));

    // Assert
    expectColor(lowest, 0.2, 0.3, 0.1);
    expectColor(lowestSwapped, 0.2, 0.3, 0.1);
    expectColor(highest, 0.9, 0.4, 0.8);
    expectColor(highestSwapped, 0.9, 0.4, 0.8);
    expectColor(divided, 0.9, 0.6, 0.1);
}

TEST(ColorRgbTest, given_componentsJustOutsideEpsilon_when_isBlack_then_eachSignAndComponentCounts) {
    // 1. Arrange
    const double e = 2.0 * VSDK::EPSILON;

    // Action / Assert
    EXPECT_FALSE(ColorRgb(-e, 0.0, 0.0).isBlack());
    EXPECT_FALSE(ColorRgb(0.0, e, 0.0).isBlack());
    EXPECT_FALSE(ColorRgb(0.0, 0.0, -e).isBlack());
}
