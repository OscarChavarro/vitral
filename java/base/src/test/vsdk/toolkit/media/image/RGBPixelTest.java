package vsdk.toolkit.media.image;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.common.color.ColorRgb;

import static org.assertj.core.api.Assertions.assertThat;

class RGBPixelTest
{
    @ParameterizedTest
    @CsvSource({
        "0.0,  0.2, 1.0, '<0, 51, 255>'",
        "0.4,  0.6, 0.8, '<102, 153, 204>'",
        "-1.0, 2.0, 0.0, '<0, 255, 0>'",
        "1.5, -0.5, 7.0, '<255, 0, 255>'",
        "0.0,  0.0, -2.0, '<0, 0, 0>'"
    })
    void given_color_when_imported_then_componentsAreClampedAndScaled(
        double r, double g, double b, String expected)
    {
        // 1. Arrange
        final RGBPixel pixel = new RGBPixel();

        // Action
        pixel.importFromColorRgb(new ColorRgb(r, g, b));

        // Assert
        assertThat(pixel).hasToString(expected);
    }

    @Test
    void given_everyByteValue_when_importedFromItsColor_then_itIsKept()
    {
        // 1. Arrange
        final RGBPixel pixel = new RGBPixel();

        for ( int i = 0; i < 256; i++ ) {
            // Action
            pixel.importFromColorRgb(new ColorRgb(i / 255.0, 0, 0));

            // Assert
            assertThat(pixel.getR() & 0xFF).isEqualTo(i);
        }
    }

    @Test
    void given_oneComponent_when_isBlack_then_anyValueCounts()
    {
        // 1. Arrange
        final RGBPixel black = new RGBPixel();
        final RGBPixel red = new RGBPixel();
        final RGBPixel green = new RGBPixel();
        final RGBPixel blue = new RGBPixel();

        // Action
        red.setR((byte)1);
        green.setG((byte)-1);
        blue.setB((byte)255);

        // Assert
        assertThat(black.isBlack()).isTrue();
        assertThat(red.isBlack()).isFalse();
        assertThat(green.isBlack()).isFalse();
        assertThat(blue.isBlack()).isFalse();
        assertThat(green.getG()).isEqualTo((byte)255);
        assertThat(blue.getB()).isEqualTo((byte)255);
    }
}
