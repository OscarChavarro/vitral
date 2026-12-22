package vsdk.toolkit.media.palette;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.common.color.ColorRgb;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class GrayScalePaletteTest
{
    /// The middle of two levels may go to any of them
    @ParameterizedTest
    @CsvSource({
        "0.0, 0.0, 0.0, 0.0",
        "1.0, 1.0, 1.0, 255.0",
        "1.0, 0.5, 0.0, 127.5",
        "0.25, 0.0, 0.5, 63.75",
        "-3.0, 0.0, 0.0, 0.0",
        "4.0, 1.0, 1.0, 255.0"
    })
    void given_color_when_selectNearestIndexToRgb_then_itsAverageLevelIsUsed(
        double r, double g, double b, double expected)
    {
        // 1. Arrange
        final GrayScalePalette palette = new GrayScalePalette();

        // Action
        final int index = palette.selectNearestIndexToRgb(new ColorRgb(r, g, b));

        // Assert
        assertThat((double)index).isCloseTo(expected, within(1.0));
    }

    /**
    Once a color changes the palette is not a pure gray scale, and its colors
    have to be compared.
    */
    @ParameterizedTest
    @ValueSource(ints = {0, 1, 2, 3})
    void given_modifiedPalette_when_selectNearestIndexToRgb_then_newColorIsFound(int operation)
    {
        // 1. Arrange
        final GrayScalePalette palette = new GrayScalePalette();
        final ColorRgb red = new ColorRgb(1, 0, 0);

        // Action
        switch ( operation ) {
            case 0 -> palette.setColorAt(7, red);
            case 1 -> palette.setColorAt(7, 1, 0, 0);
            case 2 -> palette.addColor(red);
            default -> palette.addColor(1, 0, 0);
        }

        // Assert
        assertThat(palette.selectNearestIndexToRgb(red)).isEqualTo(operation < 2 ? 7 : 256);
        assertThat(palette.selectNearestIndexToRgb(new ColorRgb(1, 1, 1))).isEqualTo(255);
    }

    @Test
    void given_smallerScale_when_selectNearestIndexToRgb_then_levelsFollowItsSize()
    {
        // 1. Arrange
        final GrayScalePalette palette = new GrayScalePalette();
        palette.init(5);

        // Action
        final int index = palette.selectNearestIndexToRgb(new ColorRgb(0.75, 0.75, 0.75));

        // Assert
        assertThat(index).isEqualTo(3);
    }

    @Test
    void given_itsOwnColors_when_selectNearestIndexToRgb_then_eachOneIsFound()
    {
        // 1. Arrange
        final GrayScalePalette palette = new GrayScalePalette();

        for ( int i = 0; i < 256; i++ ) {
            // Action
            final int index = palette.selectNearestIndexToRgb(palette.getColorAt(i));

            // Assert
            assertThat(index).isEqualTo(i);
        }
    }
}
