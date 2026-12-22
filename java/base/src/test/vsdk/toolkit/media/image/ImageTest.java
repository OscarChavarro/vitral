package vsdk.toolkit.media.image;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.common.color.ColorRgb;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The operations `Image` gives to all of its subclasses, over an RGB image of
2 x 2 pixels: black and red on the top row, green and white on the bottom one.
*/
class ImageTest
{
    private static final byte FULL = (byte)255;

    private RGBImageUncompressed image;

    @BeforeEach
    void createImage()
    {
        image = new RGBImageUncompressed();
        image.init(2, 2);
        image.putPixel(1, 0, FULL, (byte)0, (byte)0);
        image.putPixel(0, 1, (byte)0, FULL, (byte)0);
        image.putPixel(1, 1, FULL, FULL, FULL);
    }

    private static void expectColor(ColorRgb color, double r, double g, double b)
    {
        assertThat(color.r()).isCloseTo(r, within(1.0e-12));
        assertThat(color.g()).isCloseTo(g, within(1.0e-12));
        assertThat(color.b()).isCloseTo(b, within(1.0e-12));
    }

    /**
    With texture coordinates (u, v), the pixel (i, j) is at (i / 2, j / 2).
    Between pixels the color is the average of the neighbors, and the image
    repeats itself in both directions.
    */
    @ParameterizedTest
    @CsvSource({
        "0.0,   0.0,  0.0,  0.0,  0.0",
        "0.5,   0.0,  1.0,  0.0,  0.0",
        "0.0,   0.5,  0.0,  1.0,  0.0",
        "0.5,   0.5,  1.0,  1.0,  1.0",
        "0.25,  0.0,  0.5,  0.0,  0.0",
        "0.75,  0.0,  0.5,  0.0,  0.0",
        "0.0,   0.75, 0.0,  0.5,  0.0",
        "0.125, 0.0,  0.25, 0.0,  0.0",
        "0.25,  0.25, 0.5,  0.5,  0.25",
        "0.5,   0.25, 1.0,  0.5,  0.5",
        "3.5,  -1.75, 1.0,  0.5,  0.5",
        "-0.5, -0.5,  1.0,  1.0,  1.0"
    })
    void given_position_when_getColorRgbBiLinear_then_neighborsAreWeighted(
        double x, double y, double r, double g, double b)
    {
        // Action
        final ColorRgb color = image.getColorRgbBiLinear(x, y);

        // Assert
        expectColor(color, r, g, b);
    }

    @Test
    void given_integerPositions_when_getColorRgbNearest_then_theFirstPixelIsRepeated()
    {
        // 1. Arrange
        image.putPixel(0, 0, FULL, (byte)51, (byte)0);

        // Action
        final ColorRgb color = image.getColorRgbNearest(0.0, 0.0);
        final ColorRgb repeated = image.getColorRgbNearest(-3.0, 7.0);

        // Assert
        expectColor(color, 1.0, 0.2, 0.0);
        expectColor(repeated, 1.0, 0.2, 0.0);
    }

    @Test
    void given_colors_when_getPixel8bitGrayScale_then_itIsTheUnsignedAverage()
    {
        // 1. Arrange
        image.putPixel(0, 0, (byte)250, (byte)200, (byte)30);

        // Action
        final int gray = image.getPixel8bitGrayScale(0, 0) & 0xFF;
        final int white = image.getPixel8bitGrayScale(1, 1) & 0xFF;

        // Assert
        assertThat(gray).isEqualTo(160);
        assertThat(white).isEqualTo(255);
    }

    @Test
    void given_image_when_createTestPattern_then_itIsACheckerBoardWithACross()
    {
        // 1. Arrange
        final String[] expected = {
            ".#G#.",
            "#.G.#",
            "RRGRR",
            "#.G.#",
            ".#G#."};
        image.init(5, 5);

        // Action
        image.createTestPattern();

        // Assert
        for ( int y = 0; y < 5; y++ ) {
            final StringBuilder row = new StringBuilder();
            for ( int x = 0; x < 5; x++ ) {
                row.append(switch ( image.getPixelRgb(x, y).toString() ) {
                    case "<0, 0, 0>" -> '.';
                    case "<255, 255, 255>" -> '#';
                    case "<255, 0, 0>" -> 'R';
                    case "<0, 255, 0>" -> 'G';
                    default -> '?';
                });
            }
            assertThat(row).hasToString(expected[y]);
        }
    }

    /// Each pixel covers the same part of [0, 1)
    @ParameterizedTest
    @CsvSource({
        "0.49, 0.49, 0, 0, 0",
        "0.51, 0.0,  1, 0, 0",
        "0.9,  0.49, 1, 0, 0",
        "0.0,  0.9,  0, 1, 0",
        "0.99, 0.99, 1, 1, 1",
        "-0.1, 0.2,  1, 0, 0",
        "-1.0e-18, -1.0e-18, 1, 1, 1"
    })
    void given_position_when_getColorRgbNearest_then_everyPixelIsReachable(
        double x, double y, double r, double g, double b)
    {
        // Action
        final ColorRgb color = image.getColorRgbNearest(x, y);

        // Assert
        expectColor(color, r, g, b);
    }

    /// The fractional part of -1e-18 is rounded to 1, the place of the first pixel
    @Test
    void given_tinyNegativePosition_when_getColorRgbBiLinear_then_itIsTheFirstPixel()
    {
        // 1. Arrange
        image.putPixel(0, 0, FULL, (byte)51, (byte)0);

        // Action
        final ColorRgb color = image.getColorRgbBiLinear(-1.0e-18, -1.0e-18);

        // Assert
        expectColor(color, 1.0, 0.2, 0.0);
    }
}
