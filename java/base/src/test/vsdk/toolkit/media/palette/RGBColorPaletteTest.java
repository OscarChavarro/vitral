package vsdk.toolkit.media.palette;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.common.color.ColorRgb;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class RGBColorPaletteTest
{
    private static final ColorRgb RED = new ColorRgb(1, 0, 0);
    private static final ColorRgb GREEN = new ColorRgb(0, 1, 0);
    private static final ColorRgb BLUE = new ColorRgb(0, 0, 1);

    private RGBColorPalette palette;

    @BeforeEach
    void createPalette()
    {
        palette = new RGBColorPalette();
        palette.init(0);
        palette.addColor(RED);
        palette.addColor(0, 1, 0);
        palette.addColor(BLUE);
    }

    @Test
    void given_newPalette_when_read_then_itIsAGrayScaleOf256Levels()
    {
        // Action
        final RGBColorPalette gray = new RGBColorPalette();

        // Assert
        assertThat(gray.size()).isEqualTo(256);
        for ( int i = 0; i < 256; i++ ) {
            final ColorRgb color = gray.getColorAt(i);
            assertThat(color.r()).isCloseTo(i / 255.0, within(1.0e-12));
            assertThat(color.g()).isEqualTo(color.r());
            assertThat(color.b()).isEqualTo(color.r());
        }
    }

    /// Each color covers the same part of [0, 1]
    @ParameterizedTest
    @CsvSource({"-1.0, 0", "0.0, 0", "0.3, 0", "0.34, 1", "0.66, 1", "0.67, 2", "1.0, 2", "9.0, 2"})
    void given_parameter_when_evalNearest_then_aStoredColorIsReturned(double t, int expected)
    {
        // Action
        final ColorRgb color = palette.evalNearest(t);

        // Assert
        assertThat(color).isEqualTo(palette.getColorAt(expected));
    }

    @ParameterizedTest
    @CsvSource({
        "-1.0, 1.0, 0.0, 0.0",
        "0.0,  1.0, 0.0, 0.0",
        "0.25, 0.5, 0.5, 0.0",
        "0.5,  0.0, 1.0, 0.0",
        "0.875, 0.0, 0.25, 0.75",
        "1.0,  0.0, 0.0, 1.0",
        "2.0,  0.0, 0.0, 1.0"
    })
    void given_parameter_when_evalLinear_then_neighborsAreInterpolated(
        double t, double r, double g, double b)
    {
        // Action
        final ColorRgb color = palette.evalLinear(t);

        // Assert
        assertThat(color.distance(new ColorRgb(r, g, b))).isLessThan(1.0e-12);
    }

    @Test
    void given_indexOutOfRange_when_used_then_itIsIgnored()
    {
        // Action
        palette.setColorAt(-1, RED);
        palette.setColorAt(3, RED);
        palette.setColorAt(-1, 1, 1, 1);
        palette.setColorAt(3, 1, 1, 1);

        // Assert
        assertThat(palette.size()).isEqualTo(3);
        assertThat(palette.getColorAt(-1)).isNull();
        assertThat(palette.getColorAt(3)).isNull();
        assertThat(palette.getColorAt(0)).isEqualTo(RED);
        assertThat(palette.getColorAt(1)).isEqualTo(GREEN);
        assertThat(palette.getColorAt(2)).isEqualTo(BLUE);
    }

    @Test
    void given_validIndex_when_setColorAt_then_onlyThatColorChanges()
    {
        // Action
        palette.setColorAt(0, GREEN);
        palette.setColorAt(2, 0.25, 0.5, 0.75);

        // Assert
        assertThat(palette.getColorAt(0)).isEqualTo(GREEN);
        assertThat(palette.getColorAt(1)).isEqualTo(GREEN);
        assertThat(palette.getColorAt(2)).isEqualTo(new ColorRgb(0.25, 0.5, 0.75));
    }

    @Test
    void given_color_when_selectNearestIndexToRgb_then_distanceIsMinimum()
    {
        // Action / Assert
        assertThat(palette.selectNearestIndexToRgb(new ColorRgb(0.6, 0.5, 0.0))).isZero();
        assertThat(palette.selectNearestIndexToRgb(new ColorRgb(0.5, 0.6, 0.1))).isEqualTo(1);
        assertThat(palette.selectNearestIndexToRgb(new ColorRgb(0.0, 0.0, 9.0))).isEqualTo(2);
    }

    @Test
    void given_coloredPalette_when_buildGrayLevelsTable_then_sizeIsKept()
    {
        // Action
        palette.buildGrayLevelsTable();

        // Assert
        assertThat(palette.size()).isEqualTo(3);
        assertThat(palette.getColorAt(0)).isEqualTo(new ColorRgb(0, 0, 0));
        assertThat(palette.getColorAt(1)).isEqualTo(new ColorRgb(0.5, 0.5, 0.5));
        assertThat(palette.getColorAt(2)).isEqualTo(new ColorRgb(1, 1, 1));
    }

    @Test
    void given_singleColor_when_evalLinear_then_itIsReturned()
    {
        // 1. Arrange
        final RGBColorPalette single = new RGBColorPalette();
        single.init(0);
        single.addColor(GREEN);

        // Action
        final ColorRgb first = single.evalLinear(0.0);
        final ColorRgb last = single.evalLinear(1.0);

        // Assert
        assertThat(first).isEqualTo(GREEN);
        assertThat(last).isEqualTo(GREEN);
    }

    @Test
    void given_singleLevel_when_buildGrayLevelsTable_then_itIsBlack()
    {
        // 1. Arrange
        final RGBColorPalette single = new RGBColorPalette();

        // Action
        single.init(1);

        // Assert
        assertThat(single.getColorAt(0)).isEqualTo(new ColorRgb(0, 0, 0));
    }
}
