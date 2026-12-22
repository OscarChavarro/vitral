package vsdk.toolkit.media.image;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.common.memoryManagement.CountingArrayAllocator;
import vsdk.toolkit.media.palette.RGBColorPalette;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class IndexedColorImageUncompressedTest
{
    private IndexedColorImageUncompressed image;

    @BeforeEach
    void createImage()
    {
        image = new IndexedColorImageUncompressed();
        image.init(3, 2);
    }

    /// Black for index 0 and the given color for index 255
    private static RGBColorPalette ramp(double r, double g, double b)
    {
        final RGBColorPalette palette = new RGBColorPalette();
        palette.init(2);
        palette.setColorAt(1, r, g, b);
        return palette;
    }

    @Test
    void given_indices_when_stored_then_theyAreUnsignedAndRowByRow()
    {
        // Action
        image.putPixel(2, 0, 200);
        image.putPixel(0, 1, (byte)-1);

        // Assert
        assertThat(image.getPixel(2, 0)).isEqualTo(200);
        assertThat(image.getPixel(0, 1)).isEqualTo(255);
        assertThat(image.getPixel8bitGrayScale(2, 0)).isEqualTo((byte)200);
        assertThat(image.getRawImage())
            .containsExactly(0, 0, 200, 255, 0, 0);
    }

    @ParameterizedTest
    @ValueSource(booleans = {true, false})
    void given_usedImage_when_initialized_then_itHasTheNewSizeAndIndexZero(boolean isFilled)
    {
        // 1. Arrange
        image.putPixel(0, 0, 9);

        // Action
        final boolean isInitialized = isFilled ? image.init(4, 1) : image.initNoFill(4, 1);

        // Assert
        assertThat(isInitialized).isTrue();
        assertThat(image.getXSize()).isEqualTo(4);
        assertThat(image.getYSize()).isEqualTo(1);
        assertThat(image.getRawImage()).containsExactly(0, 0, 0, 0);
    }

    @Test
    void given_negativeSize_when_initialized_then_itIsReported()
    {
        // Action / Assert
        assertThat(image.init(-1, 2)).isFalse();
        assertThat(image.initNoFill(2, -1)).isFalse();
    }

    @Test
    void given_noPalette_when_created_then_defaultGrayScaleIsUsed()
    {
        // Action
        final IndexedColorImageUncompressed created = new IndexedColorImageUncompressed(null);

        // Assert
        assertThat(created.getColorTable().size()).isEqualTo(256);
        assertThat(created.getColorTable().evalLinear(0.5).g()).isCloseTo(0.5, within(1.0e-9));
    }

    @Test
    void given_palette_when_getPixelRgb_then_indexIsTheParameterOfItsColors()
    {
        // 1. Arrange
        final IndexedColorImageUncompressed colored =
            new IndexedColorImageUncompressed(ramp(1.0, 0.0, 0.8));
        colored.init(2, 1);
        colored.putPixel(1, 0, 255);
        final RGBPixel read = new RGBPixel();

        // Action
        colored.getPixelRgb(1, 0, read);

        // Assert
        assertThat(read).hasToString("<255, 0, 204>");
        assertThat(colored.getPixelRgb(1, 0)).hasToString("<255, 0, 204>");
        assertThat(colored.getPixelRgb(0, 0).isBlack()).isTrue();
    }

    @Test
    void given_otherPalette_when_setColorTable_then_pixelsChangeTheirColor()
    {
        // 1. Arrange
        final RGBColorPalette green = ramp(0.0, 1.0, 0.0);
        image.putPixel(0, 0, 255);

        // Action
        image.setColorTable(green);

        // Assert
        assertThat(image.getColorTable()).isSameAs(green);
        assertThat(image.getPixelRgb(0, 0)).hasToString("<0, 255, 0>");
    }

    /// 85 of 255 is one third of the ramp
    @Test
    void given_grayPixels_when_putPixelRgb_then_nearestLevelIsStored()
    {
        // 1. Arrange
        final RGBPixel pixel = new RGBPixel();
        pixel.r = (byte)80;
        pixel.g = (byte)85;
        pixel.b = (byte)90;

        // Action
        image.putPixelRgb(1, 1, pixel);

        // Assert
        assertThat(image.getPixel(1, 1)).isEqualTo(85);
    }

    @Test
    void given_paletteRamp_when_exportToRgbImage_then_everyPixelHasItsColor()
    {
        // 1. Arrange
        image.setColorTable(ramp(1.0, 1.0, 0.0));
        image.putPixel(2, 0, 255);
        image.putPixel(0, 1, 255);

        // Action
        final RGBImageUncompressed exported = image.exportToRgbImage();

        // Assert
        for ( int y = 0; y < 2; y++ ) {
            for ( int x = 0; x < 3; x++ ) {
                assertThat(exported.getPixelRgb(x, y))
                    .hasToString(image.getPixel(x, y) == 255 ? "<255, 255, 0>" : "<0, 0, 0>");
            }
        }
    }

    @Test
    void given_grayImage_when_exportToRgbaImage_then_levelsAreKept()
    {
        // 1. Arrange
        image.putPixel(2, 0, 255);
        image.putPixel(0, 1, 77);

        // Action
        final RGBAImageUncompressed exported = image.exportToRgbaImage();

        // Assert
        assertThat(exported.getPixelRgb(2, 0)).hasToString("<255, 255, 255>");
        assertThat(exported.getPixelRgb(0, 1)).hasToString("<77, 77, 77>");
        assertThat(exported.getPixelRgb(1, 1)).hasToString("<0, 0, 0>");
    }

    @Test
    void given_image_when_movedToOtherAllocator_then_indicesAreKept()
    {
        // 1. Arrange
        final CountingArrayAllocator allocator = new CountingArrayAllocator();
        final IndexedColorImageUncompressed empty = new IndexedColorImageUncompressed();
        image.putPixel(1, 1, 42);

        // Action
        image.setArrayAllocator(allocator);
        empty.setArrayAllocator(allocator);

        // Assert
        assertThat(allocator.getAllocations()).isEqualTo(1);
        assertThat(image.getRawImage()).containsExactly(0, 0, 0, 0, 42, 0);
        assertThat(image.getSizeInBytes() - empty.getSizeInBytes()).isEqualTo(6);
    }

    @Test
    void given_smallPalette_when_getPixelRgb_then_indexSelectsTheColor()
    {
        // 1. Arrange
        final RGBColorPalette palette = new RGBColorPalette();
        palette.init(0);
        palette.addColor(1, 0, 0);
        palette.addColor(0, 1, 0);
        palette.addColor(0, 0, 1);
        image.setColorTable(palette);

        // Action
        for ( int i = 0; i < 3; i++ ) {
            image.putPixel(i, 0, i);
        }
        image.putPixel(0, 1, 200);

        // Assert
        assertThat(image.getPixelRgb(0, 0)).hasToString("<255, 0, 0>");
        assertThat(image.getPixelRgb(1, 0)).hasToString("<0, 255, 0>");
        assertThat(image.getPixelRgb(2, 0)).hasToString("<0, 0, 255>");
        // There is no color 200: the last one is used
        assertThat(image.getPixelRgb(0, 1)).hasToString("<0, 0, 255>");
    }

    @Test
    void given_grayScale_when_getPixelRgb_then_everyLevelIsExact()
    {
        for ( int i = 0; i < 256; i++ ) {
            // 1. Arrange
            image.putPixel(0, 0, i);

            // Action
            final RGBPixel pixel = image.getPixelRgb(0, 0);

            // Assert
            assertThat(pixel).hasToString("<" + i + ", " + i + ", " + i + ">");
        }
    }
}
