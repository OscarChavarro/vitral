package vsdk.toolkit.common.color;

import java.util.Locale;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDK;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
Java-side coverage of the arithmetic of the immutable `ColorRgb`, mirroring
the C++ inline implementation of `cpp/base/src/main/vsdk/toolkit/common/color/ColorRgb.h`
(the C++ port has no dedicated test for it): every operation returns a new
color, leaves its operands untouched and evaluates its components in the
documented order.
*/
class ColorRgbTest
{
    private static void expectColor(ColorRgb c, double r, double g, double b)
    {
        assertThat(c.getR()).isEqualTo(r);
        assertThat(c.getG()).isEqualTo(g);
        assertThat(c.getB()).isEqualTo(b);
    }

    @Test
    void given_colors_when_combined_then_componentWiseResultsAndOperandsUntouched()
    {
        // 1. Arrange
        ColorRgb a = new ColorRgb(0.5, -0.25, 2.0);
        ColorRgb b = new ColorRgb(0.25, 0.5, -1.0);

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

    @Test
    void given_zeroDivisors_when_divided_then_componentsAreKept()
    {
        // 1. Arrange
        ColorRgb a = new ColorRgb(3.0, 6.0, -9.0);

        // Action
        ColorRgb firstScaledInverse = a.scaleInverse(3.0);
        ColorRgb secondScaledInverse = a.scaleInverse(0.0);
        ColorRgb firstQuotient = a.divide(new ColorRgb(2.0, 0.0, -3.0));
        ColorRgb secondQuotient = a.divide(new ColorRgb());

        // Assert
        // scaleInverse multiplies by the reciprocal, computed once
        expectColor(firstScaledInverse, (1.0 / 3.0) * 3.0, (1.0 / 3.0) * 6.0,
            (1.0 / 3.0) * -9.0);
        expectColor(secondScaledInverse, 3.0, 6.0, -9.0);
        expectColor(firstQuotient, 1.5, 6.0, 3.0);
        expectColor(secondQuotient, 3.0, 6.0, -9.0);
    }

    @Test
    void given_color_when_reduced_then_scalarSummariesMatch()
    {
        // 1. Arrange
        ColorRgb c = new ColorRgb(-0.5, 0.25, 0.75);

        // Action
        double sumAbsComponents = c.sumAbsComponents();
        double firstMaximumComponent = c.maximumComponent();
        double secondMaximumComponent = new ColorRgb(0.9, 0.1, 0.3).maximumComponent();
        double thirdMaximumComponent = new ColorRgb(0.1, 0.9, 0.3).maximumComponent();
        double average = c.average();

        // Assert
        assertThat(sumAbsComponents).isEqualTo(1.5);
        assertThat(firstMaximumComponent).isEqualTo(0.75);
        assertThat(secondMaximumComponent).isEqualTo(0.9);
        assertThat(thirdMaximumComponent).isEqualTo(0.9);
        assertThat(average).isEqualTo((-0.5 + 0.25 + 0.75) / 3.0);
    }

    @Test
    void given_nearlyBlackColors_when_tested_then_epsilonBoundIsStrict()
    {
        // Action
        double e = VSDK.EPSILON;

        // Assert
        assertThat(new ColorRgb().isBlack()).isTrue();
        assertThat(new ColorRgb(0.5 * e, -0.5 * e, 0.0).isBlack()).isTrue();
        assertThat(new ColorRgb(e, 0.0, 0.0).isBlack()).isFalse();
        assertThat(new ColorRgb(0.0, -e, 0.0).isBlack()).isFalse();
        assertThat(new ColorRgb(0.0, 0.0, 2.0 * e).isBlack()).isFalse();
    }

    @Test
    void given_color_when_exportedToFloatArray_then_itIsOpaque()
    {
        // Action
        float[] components = new ColorRgb(0.25, 0.5, 2.0).exportToFloatArrayVector();

        // Assert
        assertThat(components).containsExactly(0.25f, 0.5f, 2.0f, 1.0f);
    }

    @Test
    void given_twoColors_when_distance_then_itIsEuclideanAndSymmetric()
    {
        // 1. Arrange
        ColorRgb a = new ColorRgb(1.0, 2.0, 3.0);
        ColorRgb b = new ColorRgb(3.0, 5.0, 9.0);

        // Action
        double forward = a.distance(b);
        double backward = b.distance(a);
        double fromClass = ColorRgb.distance(a, b);

        // Assert
        // 2^2 + 3^2 + 6^2 = 7^2
        assertThat(forward).isEqualTo(7.0);
        assertThat(backward).isEqualTo(7.0);
        assertThat(fromClass).isEqualTo(7.0);
    }

    @Test
    void given_color_when_compared_then_equalityIsComponentWiseAndHashIsConsistent()
    {
        // 1. Arrange
        ColorRgb color = new ColorRgb(0.1, 0.2, 0.3);

        // Action
        ColorRgb copy = new ColorRgb(color);

        // Assert
        assertThat(copy).isEqualTo(color).hasSameHashCodeAs(color).isNotSameAs(color);
        assertThat(color)
            .isNotEqualTo(new ColorRgb(0.9, 0.2, 0.3))
            .isNotEqualTo(new ColorRgb(0.1, 0.9, 0.3))
            .isNotEqualTo(new ColorRgb(0.1, 0.2, 0.9))
            .isNotEqualTo(null)
            .isNotEqualTo("<0.10, 0.20, 0.30>");
        assertThat(copy.r()).isEqualTo(0.1);
        assertThat(copy.g()).isEqualTo(0.2);
        assertThat(copy.b()).isEqualTo(0.3);
    }

    @Test
    void given_noSourceColor_when_copied_then_theProblemIsNamed()
    {
        // Action / Assert
        assertThatThrownBy(() -> new ColorRgb(null))
            .isInstanceOf(NullPointerException.class)
            .hasMessageContaining("ColorRgb");
    }

    @Test
    void given_color_when_convertedToText_then_componentsHaveTwoDecimals()
    {
        // 1. Arrange
        Locale previousLocale = Locale.getDefault();
        Locale.setDefault(Locale.ROOT);

        // Action
        String text;
        try {
            text = new ColorRgb(0.126, 0.5, 1.0).toString();
        }
        finally {
            Locale.setDefault(previousLocale);
        }

        // Assert
        assertThat(text).isEqualTo("<0.13, 0.50, 1.00>");
    }

    @Test
    void given_descendingBlueAndGreen_when_maximumComponent_then_greatestOfTheLastTwoWins()
    {
        // Action
        double blueOverGreen = new ColorRgb(0.1, 0.3, 0.9).maximumComponent();
        double blueOverRed = new ColorRgb(0.3, 0.1, 0.9).maximumComponent();

        // Assert
        assertThat(blueOverGreen).isEqualTo(0.9);
        assertThat(blueOverRed).isEqualTo(0.9);
    }

    @Test
    void given_crossedColors_when_minimumMaximumAndDivide_then_eachComponentIsDecidedAlone()
    {
        // 1. Arrange
        final ColorRgb warm = new ColorRgb(0.9, 0.3, 0.1);
        final ColorRgb cold = new ColorRgb(0.2, 0.4, 0.8);

        // Action
        final ColorRgb lowest = warm.minimum(cold);
        final ColorRgb lowestSwapped = cold.minimum(warm);
        final ColorRgb highest = warm.maximum(cold);
        final ColorRgb highestSwapped = cold.maximum(warm);
        final ColorRgb divided = warm.divide(new ColorRgb(0.0, 0.5, 0.0));

        // Assert
        expectColor(lowest, 0.2, 0.3, 0.1);
        expectColor(lowestSwapped, 0.2, 0.3, 0.1);
        expectColor(highest, 0.9, 0.4, 0.8);
        expectColor(highestSwapped, 0.9, 0.4, 0.8);
        expectColor(divided, 0.9, 0.6, 0.1);
    }

    @Test
    void given_componentsJustOutsideEpsilon_when_isBlack_then_eachSignAndComponentCounts()
    {
        // 1. Arrange
        final double e = 2.0 * VSDK.EPSILON;

        // Action / Assert
        assertThat(new ColorRgb(-e, 0.0, 0.0).isBlack()).isFalse();
        assertThat(new ColorRgb(0.0, e, 0.0).isBlack()).isFalse();
        assertThat(new ColorRgb(0.0, 0.0, -e).isBlack()).isFalse();
    }
}
