package vsdk.toolkit.media.image;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.memoryManagement.CountingArrayAllocator;

import static org.assertj.core.api.Assertions.assertThat;

class RGBImageFloatUncompressedTest
{
    private RGBImageFloatUncompressed image;

    @BeforeEach
    void createImage()
    {
        image = new RGBImageFloatUncompressed();
        image.init(3, 2);
    }

    @Test
    void given_radianceValues_when_stored_then_theirFullRangeIsKept()
    {
        // Action
        image.putPixel(2, 1, 1.0e6, -0.25, 1.0e-9);
        image.putPixel(0, 0, new ColorRgb(3.0, 2.0, 1.0));

        // Assert
        assertThat(image.getPixel(2, 1)).isEqualTo(new ColorRgb(1.0e6, -0.25, 1.0e-9));
        assertThat(image.getPixel(0, 0)).isEqualTo(new ColorRgb(3.0, 2.0, 1.0));
        assertThat(image.getPixel(1, 0)).isEqualTo(new ColorRgb());
    }

    @ParameterizedTest
    @CsvSource({"-1.0, 0", "0.0, 0", "0.2, 51", "0.6, 153", "1.0, 255", "1.0e6, 255", "NaN, 0"})
    void given_component_when_readAsByte_then_itIsClamped(double value, int expected)
    {
        // 1. Arrange
        image.putPixel(1, 1, value, 0.0, value);

        // Action
        final RGBPixel pixel = image.getPixelRgb(1, 1);

        // Assert
        assertThat(pixel).hasToString("<" + expected + ", 0, " + expected + ">");
    }

    @Test
    void given_everyByteValue_when_writtenAndRead_then_itIsKept()
    {
        // 1. Arrange
        final RGBPixel written = new RGBPixel();

        for ( int i = 0; i < 256; i++ ) {
            written.setR((byte)i);
            written.setG((byte)(255 - i));
            written.setB((byte)(i / 2));

            // Action
            image.putPixelRgb(0, 1, written);

            // Assert
            assertThat(image.getPixelRgb(0, 1)).hasToString(written.toString());
        }
    }

    @Test
    void given_invalidSize_when_init_then_itIsRejectedAndTheImageIsKept()
    {
        // 1. Arrange
        image.putPixel(0, 0, 1, 2, 3);

        // Action
        final boolean isInitializedWithoutWidth = image.init(0, 2);
        final boolean isInitializedWithoutHeight = image.initNoFill(3, -1);

        // Assert
        assertThat(isInitializedWithoutWidth).isFalse();
        assertThat(isInitializedWithoutHeight).isFalse();
        assertThat(image.getXSize()).isEqualTo(3);
        assertThat(image.getPixel(0, 0)).isEqualTo(new ColorRgb(1, 2, 3));
    }

    @Test
    void given_usedImage_when_initWithTheSameSize_then_itIsClearedWithoutANewArray()
    {
        // 1. Arrange
        final CountingArrayAllocator allocator = new CountingArrayAllocator();
        image.putPixel(0, 0, 1, 2, 3);
        image.setArrayAllocator(allocator);
        final ColorRgb moved = image.getPixel(0, 0);

        // Action
        image.init(3, 2);
        final int allocationsWithTheSameSize = allocator.getAllocations();
        image.init(4, 2);

        // Assert
        assertThat(moved).isEqualTo(new ColorRgb(1, 2, 3));
        assertThat(allocationsWithTheSameSize).isEqualTo(1);
        assertThat(allocator.getLastLength()).isEqualTo(24);
        assertThat(image.getPixel(0, 0)).isEqualTo(new ColorRgb());
        assertThat(image.getSizeInBytes() - new RGBImageFloatUncompressed().getSizeInBytes())
            .isEqualTo(4 * 2 * 3 * 8);
    }
}
