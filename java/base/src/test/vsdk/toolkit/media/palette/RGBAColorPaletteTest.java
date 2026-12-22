package vsdk.toolkit.media.palette;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.common.color.ColorRgba;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class RGBAColorPaletteTest
{
    private RGBAColorPalette palette;

    @BeforeEach
    void createPalette()
    {
        palette = new RGBAColorPalette();
    }

    private static void expectColor(ColorRgba color, double r, double g, double b, double a)
    {
        assertThat(new double[] {color.getR(), color.getG(), color.getB(), color.getA()})
            .containsExactly(new double[] {r, g, b, a}, within(1.0e-12));
    }

    @ParameterizedTest
    @CsvSource({
        "-1.0, 1.0, 0.0, 0.0, 0.0",
        "0.0,  1.0, 0.0, 0.0, 0.0",
        "0.25, 0.5, 0.5, 0.0, 0.5",
        "0.5,  0.0, 1.0, 0.0, 1.0",
        "0.75, 0.0, 0.5, 0.5, 0.75",
        "1.0,  0.0, 0.0, 1.0, 0.5",
        "2.0,  0.0, 0.0, 1.0, 0.5"
    })
    void given_colorsWithoutPositions_when_evalLinear_then_theyAreEquallySpaced(
        double t, double r, double g, double b, double a)
    {
        // 1. Arrange
        palette.addColor(1, 0, 0, 0);
        palette.addColor(new ColorRgba(0, 1, 0, 1));
        palette.addColor(0, 0, 1, 0.5);

        // Action
        final ColorRgba color = palette.evalLinear(t);

        // Assert
        assertThat(palette.hasPositions()).isFalse();
        expectColor(color, r, g, b, a);
    }

    /// Two equal positions are a step from one color to the other
    @ParameterizedTest
    @CsvSource({
        "0.0,  0.0", "0.1, 0.25", "0.2, 0.5", "0.4, 1.0", "0.7, 0.25", "1.0, 0.0"
    })
    void given_positionedColors_when_evalLinear_then_theirIntervalIsUsed(double t, double red)
    {
        // 1. Arrange
        palette.addColorAt(0.0, new ColorRgba(0, 0, 0, 1));
        palette.addColorAt(0.4, new ColorRgba(1, 0, 0, 1));
        palette.addColorAt(0.4, new ColorRgba(0.5, 0, 0, 1));
        palette.addColorAt(1.0, new ColorRgba(0, 0, 0, 1));

        // Action
        final ColorRgba color = palette.evalLinear(t);

        // Assert
        assertThat(palette.hasPositions()).isTrue();
        assertThat(palette.getPositionAt(1)).isEqualTo(0.4);
        expectColor(color, red, 0, 0, 1);
    }

    @ParameterizedTest
    @CsvSource({"-1.0, 0", "0.49, 0", "0.5, 1", "1.0, 1", "5.0, 1"})
    void given_parameter_when_evalNearest_then_aStoredColorIsReturned(double t, double red)
    {
        // 1. Arrange
        palette.addColor(0, 0, 0, 1);
        palette.addColor(1, 0, 0, 1);

        // Action
        final ColorRgba color = palette.evalNearest(t);

        // Assert
        expectColor(color, red, 0, 0, 1);
    }

    @Test
    void given_emptyPalette_when_evaluated_then_defaultColorIsReturned()
    {
        // 1. Arrange
        final ColorRgba standard = new ColorRgba();

        // Action
        final ColorRgba nearest = palette.evalNearest(0.5);
        final ColorRgba linear = palette.evalLinear(0.5);

        // Assert
        expectColor(nearest, standard.getR(), standard.getG(), standard.getB(), standard.getA());
        expectColor(linear, standard.getR(), standard.getG(), standard.getB(), standard.getA());
    }

    @Test
    void given_oneColor_when_evaluated_then_itIsUsedEverywhere()
    {
        // 1. Arrange
        palette.addColor(0.1, 0.2, 0.3, 0.4);

        // Action / Assert
        expectColor(palette.evalLinear(0.7), 0.1, 0.2, 0.3, 0.4);
        expectColor(palette.evalNearest(1.0), 0.1, 0.2, 0.3, 0.4);
    }

    @Test
    void given_paletteColors_when_theGivenOrReturnedObjectsChange_then_paletteIsNotAffected()
    {
        // 1. Arrange
        final ColorRgba source = new ColorRgba(0.1, 0.2, 0.3, 0.4);
        palette.init(1);
        palette.setColorAt(0, source);

        // Action
        source.setR(9);
        palette.getColorAt(0).setR(9);
        palette.evalLinear(0).setR(9);
        palette.evalNearest(0).setR(9);

        // Assert
        expectColor(palette.getColorAt(0), 0.1, 0.2, 0.3, 0.4);
        assertThat(palette.colorsView()).hasSize(1);
    }

    @Test
    void given_indexOutOfRange_when_used_then_itIsIgnored()
    {
        // 1. Arrange
        palette.init(2);

        // Action
        palette.setColorAt(-1, new ColorRgba(1, 1, 1, 1));
        palette.setColorAt(2, new ColorRgba(1, 1, 1, 1));
        palette.setColorAt(-1, 1, 1, 1, 1);
        palette.setColorAt(2, 1, 1, 1, 1);
        palette.setColorAt(1, 0.5, 0.5, 0.5, 0.5);

        // Assert
        assertThat(palette.size()).isEqualTo(2);
        assertThat(palette.getColorAt(-1)).isNull();
        assertThat(palette.getColorAt(2)).isNull();
        assertThat(palette.getPositionAt(-1)).isZero();
        assertThat(palette.getPositionAt(0)).isZero();
        expectColor(palette.getColorAt(1), 0.5, 0.5, 0.5, 0.5);
    }

    @Test
    void given_usedPalette_when_init_then_colorsAndPositionsAreForgotten()
    {
        // 1. Arrange
        palette.addColorAt(0.0, new ColorRgba(1, 0, 0, 1));

        // Action
        palette.init(0);

        // Assert
        assertThat(palette.size()).isZero();
        assertThat(palette.hasPositions()).isFalse();
    }
}
