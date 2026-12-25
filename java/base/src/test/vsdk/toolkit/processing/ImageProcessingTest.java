package vsdk.toolkit.processing;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.media.image.IndexedColorImageUncompressed;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class ImageProcessingTest
{
    private RGBImageUncompressed image;
    private RGBImageUncompressed output;

    /// 4 x 3 pixels, where the pixel (x, y) is (10 x, 20 y, 200)
    @BeforeEach
    void createImages()
    {
        output = new RGBImageUncompressed();
        image = new RGBImageUncompressed();
        image.init(4, 3);
        for ( int y = 0; y < 3; y++ ) {
            for ( int x = 0; x < 4; x++ ) {
                image.putPixel(x, y, (byte)(10 * x), (byte)(20 * y), (byte)200);
            }
        }
    }

    private static String source(int x, int y)
    {
        return "<" + 10 * x + ", " + 20 * y + ", 200>";
    }

    private static RGBImageUncompressed constant(int width, int height, int r, int g, int b)
    {
        final RGBImageUncompressed created = new RGBImageUncompressed();
        created.init(width, height);
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                created.putPixel(x, y, (byte)r, (byte)g, (byte)b);
            }
        }
        return created;
    }

    /// The expected image has the source one at the given corner, over black
    private void expectPlaced(int width, int height, int left, int top)
    {
        assertThat(output.getXSize()).isEqualTo(width);
        assertThat(output.getYSize()).isEqualTo(height);
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                final int sourceX = x - left;
                final int sourceY = y - top;
                final boolean isInside =
                    sourceX >= 0 && sourceX < 4 && sourceY >= 0 && sourceY < 3;
                assertThat(output.getPixelRgb(x, y))
                    .hasToString(isInside ? source(sourceX, sourceY) : "<0, 0, 0>");
            }
        }
    }

    @Test
    void given_image_when_copiedFramedOrSquared_then_itIsPlacedOverBlack()
    {
        // Action / Assert
        ImageProcessing.copy(image, output);
        expectPlaced(4, 3, 0, 0);
        ImageProcessing.frame(image, output, 2);
        expectPlaced(8, 7, 2, 2);
        ImageProcessing.squareFill(image, output);
        expectPlaced(4, 4, 0, 0);
    }

    @Test
    void given_tallImage_when_squareFill_then_itIsCenteredHorizontally()
    {
        // 1. Arrange
        final RGBImageUncompressed tall = constant(1, 5, 9, 8, 7);

        // Action
        ImageProcessing.squareFill(tall, output);

        // Assert
        assertThat(output.getXSize()).isEqualTo(5);
        assertThat(output.getYSize()).isEqualTo(5);
        for ( int y = 0; y < 5; y++ ) {
            assertThat(output.getPixelRgb(1, y).isBlack()).isTrue();
            assertThat(output.getPixelRgb(2, y)).hasToString("<9, 8, 7>");
            assertThat(output.getPixelRgb(3, y).isBlack()).isTrue();
        }
    }

    /// The corners may be exchanged, and the region is limited to the image
    @ParameterizedTest
    @CsvSource({
        "1, 1, 2, 2, 1, 1, 2, 2",
        "2, 2, 1, 1, 1, 1, 2, 2",
        "3, 0, 3, 2, 3, 0, 1, 3",
        "-5, -5, 1, 0, 0, 0, 2, 1",
        "2, 1, 99, 99, 2, 1, 2, 2",
        "0, 0, 0, 0, 0, 0, 1, 1"
    })
    void given_region_when_extractRoi_then_bothCornersAreIncluded(
        int x0, int y0, int x1, int y1, int left, int top, int width, int height)
    {
        // Action
        ImageProcessing.extractRoi(image, output, x0, y0, x1, y1);

        // Assert
        assertThat(output.getXSize()).isEqualTo(width);
        assertThat(output.getYSize()).isEqualTo(height);
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                assertThat(output.getPixelRgb(x, y)).hasToString(source(left + x, top + y));
            }
        }
    }

    @ParameterizedTest
    @CsvSource({"4, 0, 9, 2", "0, 3, 2, 9"})
    void given_regionOutOfTheImage_when_extractRoi_then_outputIsNotChanged(
        int x0, int y0, int x1, int y1)
    {
        // 1. Arrange
        output.init(7, 7);

        // Action
        ImageProcessing.extractRoi(image, output, x0, y0, x1, y1);

        // Assert
        assertThat(output.getXSize()).isEqualTo(7);
        assertThat(output.getYSize()).isEqualTo(7);
    }

    @Test
    void given_sameSize_when_resize_then_itIsACopy()
    {
        // 1. Arrange
        output.init(4, 3);

        // Action
        ImageProcessing.resize(image, output);

        // Assert
        expectPlaced(4, 3, 0, 0);
    }

    /// The new pixels are halfway between the ones of the source
    @Test
    void given_doubleSize_when_resize_then_pixelsAreInterpolated()
    {
        // 1. Arrange
        output.init(8, 6);

        // Action
        ImageProcessing.resize(image, output);

        // Assert
        // The last column and row are mixed with the first ones
        for ( int y = 0; y < 5; y++ ) {
            for ( int x = 0; x < 7; x++ ) {
                final RGBPixel pixel = output.getPixel(x, y);
                assertThat((double)(pixel.getR() & 0xFF)).isCloseTo(5.0 * x, within(1.0));
                assertThat((double)(pixel.getG() & 0xFF)).isCloseTo(10.0 * y, within(1.0));
                assertThat((double)(pixel.getB() & 0xFF)).isCloseTo(200.0, within(1.0));
            }
        }
    }

    @Test
    void given_integerReduction_when_resize_then_eachPixelIsTheAverageOfItsBlock()
    {
        // 1. Arrange
        final RGBImageUncompressed large = new RGBImageUncompressed();
        large.init(6, 4);
        for ( int y = 0; y < 4; y++ ) {
            for ( int x = 0; x < 6; x++ ) {
                large.putPixel(x, y, (byte)(40 * x), (byte)(60 * y), (byte)255);
            }
        }
        output.init(3, 2);

        // Action
        ImageProcessing.resize(large, output);

        // Assert
        for ( int y = 0; y < 2; y++ ) {
            for ( int x = 0; x < 3; x++ ) {
                assertThat(output.getPixel(x, y))
                    .hasToString("<" + (80 * x + 20) + ", " + (120 * y + 30) + ", 255>");
            }
        }
    }

    @ParameterizedTest
    @CsvSource({"1.0", "2.2", "0.5"})
    void given_gamma_when_gammaCorrection_then_levelsFollowThePowerLaw(double gamma)
    {
        // 1. Arrange
        final IndexedColorImageUncompressed levels = new IndexedColorImageUncompressed();
        levels.init(16, 16);
        final RGBImageUncompressed colors = new RGBImageUncompressed();
        colors.init(16, 16);
        for ( int i = 0; i < 256; i++ ) {
            levels.putPixel(i % 16, i / 16, i);
            colors.putPixel(i % 16, i / 16, (byte)i, (byte)(255 - i), (byte)255);
        }

        // Action
        ImageProcessing.gammaCorrection(levels, gamma);
        ImageProcessing.gammaCorrection(colors, gamma);

        // Assert
        for ( int i = 0; i < 256; i++ ) {
            final double expected = 255 * Math.pow(i / 255.0, 1 / gamma);
            final double expectedInverse = 255 * Math.pow((255 - i) / 255.0, 1 / gamma);
            final RGBPixel color = colors.getPixel(i % 16, i / 16);
            assertThat((double)levels.getPixel(i % 16, i / 16)).isCloseTo(expected, within(1.0));
            assertThat((double)(color.getR() & 0xFF)).isCloseTo(expected, within(1.0));
            assertThat((double)(color.getG() & 0xFF)).isCloseTo(expectedInverse, within(1.0));
            assertThat(color.getB()).isEqualTo((byte)255);
        }
    }

    /**
    Distances relative to the diagonal, with two inside pixels: (1, 1) and
    (6, 4). The pixel (3, 0) is under the threshold.
    */
    @Test
    void given_insidePixels_when_processDistanceField_then_nearestDistanceIsStored()
    {
        // 1. Arrange
        final RGBImageUncompressed shape = constant(8, 6, 0, 0, 0);
        shape.putPixel(1, 1, (byte)100, (byte)100, (byte)100);
        shape.putPixel(6, 4, (byte)255, (byte)45, (byte)0);
        shape.putPixel(3, 0, (byte)99, (byte)99, (byte)99);
        final IndexedColorImageUncompressed direct = new IndexedColorImageUncompressed();
        direct.init(8, 6);
        final IndexedColorImageUncompressed optimized = new IndexedColorImageUncompressed();
        optimized.init(8, 6);

        // Action
        final boolean isDirectDone = ImageProcessing.processDistanceField(shape, direct, 100);
        final boolean isOptimizedDone =
            ImageProcessing.processDistanceFieldWithArray(shape, optimized, 100);

        // Assert
        assertThat(isDirectDone).isTrue();
        assertThat(isOptimizedDone).isTrue();
        for ( int y = 0; y < 6; y++ ) {
            for ( int x = 0; x < 8; x++ ) {
                final double distance =
                    Math.min(Math.hypot(x - 1, y - 1), Math.hypot(x - 6, y - 4));
                assertThat((double)direct.getPixel(x, y))
                    .isCloseTo(255 * distance / 10, within(1.0));
            }
        }
        assertThat(optimized.getRawImage()).isEqualTo(direct.getRawImage());
        assertThat(direct.getPixel(6, 4)).isZero();
    }

    @Test
    void given_noInsidePixels_when_processDistanceField_then_distanceIsTheMaximum()
    {
        // 1. Arrange
        final IndexedColorImageUncompressed direct = new IndexedColorImageUncompressed();
        direct.init(4, 3);
        final IndexedColorImageUncompressed optimized = new IndexedColorImageUncompressed();
        optimized.init(4, 3);

        // Action
        ImageProcessing.processDistanceField(image, direct, 255);
        ImageProcessing.processDistanceFieldWithArray(image, optimized, 255);

        // Assert
        assertThat(direct.getRawImage()).containsOnly(255);
        assertThat(optimized.getRawImage()).containsOnly(255);
    }

    @Test
    void given_imagesThatDoNotMatch_when_processDistanceField_then_itIsReported()
    {
        // 1. Arrange
        final IndexedColorImageUncompressed narrow = new IndexedColorImageUncompressed();
        narrow.init(3, 3);
        final IndexedColorImageUncompressed low = new IndexedColorImageUncompressed();
        low.init(4, 2);

        // Action / Assert
        assertThat(ImageProcessing.processDistanceField(null, narrow, 1)).isFalse();
        assertThat(ImageProcessing.processDistanceField(image, null, 1)).isFalse();
        assertThat(ImageProcessing.processDistanceField(image, narrow, 1)).isFalse();
        assertThat(ImageProcessing.processDistanceField(image, low, 1)).isFalse();
        assertThat(ImageProcessing.processDistanceFieldWithArray(null, narrow, 1)).isFalse();
        assertThat(ImageProcessing.processDistanceFieldWithArray(image, null, 1)).isFalse();
        assertThat(ImageProcessing.processDistanceFieldWithArray(image, narrow, 1)).isFalse();
        assertThat(ImageProcessing.processDistanceFieldWithArray(image, low, 1)).isFalse();
    }

    /// A dimension grows or stays while the other one shrinks
    @ParameterizedTest
    @CsvSource({"2, 8, 4, 4", "2, 8, 2, 16", "2, 8, 4, 8", "8, 2, 4, 4", "4, 4, 4, 2"})
    void given_dimensionsThatChangeInOppositeWays_when_resize_then_constantImageIsKept(
        int width, int height, int newWidth, int newHeight)
    {
        // 1. Arrange
        output.init(newWidth, newHeight);

        // Action
        ImageProcessing.resize(constant(width, height, 100, 37, 255), output);

        // Assert
        for ( int y = 0; y < newHeight; y++ ) {
            for ( int x = 0; x < newWidth; x++ ) {
                assertThat(output.getPixelRgb(x, y)).hasToString("<100, 37, 255>");
            }
        }
    }

    /// 49 fractions of 1/49 do not add up to 1
    @Test
    void given_blocksOfAnySize_when_resize_then_constantImageIsKept()
    {
        // 1. Arrange
        output.init(2, 2);

        // Action
        ImageProcessing.resize(constant(14, 14, 100, 37, 255), output);

        // Assert
        assertThat(output.getPixelRgb(1, 1)).hasToString("<100, 37, 255>");
    }
}
