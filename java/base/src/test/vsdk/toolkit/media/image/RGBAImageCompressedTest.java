package vsdk.toolkit.media.image;

import java.util.function.Consumer;
import java.util.stream.Stream;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.MethodSource;

import vsdk.toolkit.common.VSDKFatalException;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class RGBAImageCompressedTest
{
    private static final byte[] BLOCK = {1, 2, 3, 4, 5, 6, 7, 8};

    /**
    S3TC formats: blocks of 4 x 4 pixels, of 8 bytes in DXT1 and 16 bytes in
    DXT3 and DXT5; incomplete blocks are stored complete.
    */
    @ParameterizedTest
    @CsvSource({
        "256, 256, 1, 32768",
        "256, 256, 3, 65536",
        "256, 256, 5, 65536",
        "1, 1, 1, 8",
        "4, 4, 5, 16",
        "5, 4, 1, 16",
        "5, 9, 3, 96",
        "16, 16, 0, 0"
    })
    void given_sizeAndFormat_when_calculateTopLevelDataSize_then_blocksAreCounted(
        int width, int height, int format, int expected)
    {
        // Action
        final int size =
            RGBAImageCompressed.calculateTopLevelDataSize(width, height, format);

        // Assert
        assertThat(size).isEqualTo(expected);
    }

    @Test
    void given_compressedData_when_initialized_then_anIndependentCopyIsKept()
    {
        // 1. Arrange
        final RGBAImageCompressed image = new RGBAImageCompressed();
        final byte[] source = BLOCK.clone();

        // Action
        final boolean isInitialized =
            image.initCompressed(4, 3, RGBAImageCompressed.COMPRESSION_DXT1, source);
        source[0] = 99;

        // Assert
        assertThat(isInitialized).isTrue();
        assertThat(image.getXSize()).isEqualTo(4);
        assertThat(image.getYSize()).isEqualTo(3);
        assertThat(image.getCompressionFormat()).isEqualTo(RGBAImageCompressed.COMPRESSION_DXT1);
        assertThat(image.getCompressedDataSize()).isEqualTo(8);
        assertThat(image.getRawImage()).isEqualTo(BLOCK);
        final byte[] direct = new byte[8];
        image.getRawImageDirectBuffer().get(direct);
        assertThat(direct).isEqualTo(BLOCK);
        // A second request starts again from the first byte
        assertThat(image.getRawImageDirectBuffer().position()).isZero();
        assertThat(image.getSizeInBytes() - new RGBAImageCompressed().getSizeInBytes())
            .isEqualTo(8);
    }

    @ParameterizedTest
    @CsvSource({"0, 4, 8", "4, -1, 8", "4, 4, -1", "4, 4, 7", "8, 4, 8"})
    void given_invalidData_when_initialized_then_theImageIsLeftEmpty(
        int width, int height, int dataSize)
    {
        // 1. Arrange
        final RGBAImageCompressed image = new RGBAImageCompressed();
        image.setRawImage(4, 4, RGBAImageCompressed.COMPRESSION_DXT1, BLOCK);

        // Action
        final boolean isInitialized = image.initCompressed(width, height,
            RGBAImageCompressed.COMPRESSION_DXT1, dataSize < 0 ? null : new byte[dataSize]);

        // Assert
        assertThat(isInitialized).isFalse();
        assertThat(image.getXSize()).isZero();
        assertThat(image.getYSize()).isZero();
        assertThat(image.getRawImage()).isNull();
        assertThat(image.getCompressedDataSize()).isZero();
        assertThat(image.getCompressionFormat())
            .isEqualTo(RGBAImageCompressed.COMPRESSION_UNKNOWN);
    }

    @Test
    void given_compressedImage_when_cloned_then_theCopySurvivesTheOriginal() throws Exception
    {
        // 1. Arrange
        final RGBAImageCompressed image = new RGBAImageCompressed();
        image.setRawImage(2, 4, RGBAImageCompressed.COMPRESSION_DXT1, BLOCK);

        // Action
        final RGBAImageCompressed copy = image.clone();
        image.dettach();

        // Assert
        assertThat(image.getRawImage()).isNull();
        assertThat(copy.getRawImage()).isEqualTo(BLOCK);
        assertThat(copy.getXSize()).isEqualTo(2);
        assertThat(copy.getCompressionFormat()).isEqualTo(RGBAImageCompressed.COMPRESSION_DXT1);
    }

    @Test
    void given_sizeWithoutData_when_initNoFill_then_thereAreNoBlocks()
    {
        // 1. Arrange
        final RGBAImageCompressed image = new RGBAImageCompressed();
        image.setRawImage(4, 4, RGBAImageCompressed.COMPRESSION_DXT1, BLOCK);

        // Action
        final boolean isInitialized = image.initNoFill(64, 32);

        // Assert
        assertThat(isInitialized).isTrue();
        assertThat(image.getXSize()).isEqualTo(64);
        assertThat(image.getYSize()).isEqualTo(32);
        assertThat(image.getRawImage()).isEmpty();
        assertThat(image.getCompressedDataSize()).isZero();
    }

    private static Stream<Consumer<RGBAImageCompressed>> pixelOperations()
    {
        final byte zero = 0;
        return Stream.of(
            image -> image.putPixel(0, 0, zero, zero, zero),
            image -> image.putPixel(0, 0, zero, zero, zero, zero),
            image -> image.putPixel(0, 0, new RGBAPixel()),
            image -> image.putPixelRgb(0, 0, new RGBPixel()),
            image -> image.getPixel(0, 0),
            image -> image.getPixelRgb(0, 0),
            image -> image.getPixelRgb(0, 0, new RGBPixel()),
            image -> image.getPixelRgba(0, 0, new RGBAPixel()));
    }

    @ParameterizedTest
    @MethodSource("pixelOperations")
    void given_compressedImage_when_pixelIsAccessed_then_itIsNotSupported(
        Consumer<RGBAImageCompressed> operation)
    {
        // 1. Arrange
        final RGBAImageCompressed image = new RGBAImageCompressed();
        image.setRawImage(4, 4, RGBAImageCompressed.COMPRESSION_DXT1, BLOCK);

        // Action / Assert
        assertThatThrownBy(() -> operation.accept(image))
            .isInstanceOf(VSDKFatalException.class)
            .hasMessageContaining("not implemented for RGBAImageCompressed");
        assertThat(image.getRawImage()).isEqualTo(BLOCK);
    }

    /**
    @return a DXT1 block of colors c0 and c1 (RGB 565), with the given 2 bit
    indexes for its first and second rows, the rest 0
    */
    private static byte[] dxt1Block(int c0, int c1, int firstRow, int secondRow)
    {
        return new byte[] {
            (byte)(c0 & 0xFF), (byte)(c0 >> 8),
            (byte)(c1 & 0xFF), (byte)(c1 >> 8),
            (byte)firstRow, (byte)secondRow, 0, 0
        };
    }

    private static int[] pixel(byte[] rgba, int i)
    {
        return new int[] {
            rgba[4 * i] & 0xFF, rgba[4 * i + 1] & 0xFF,
            rgba[4 * i + 2] & 0xFF, rgba[4 * i + 3] & 0xFF
        };
    }

    @Test
    void given_opaqueDxt1Block_when_decompressed_then_fourColorsInterpolatedInThirds()
    {
        // 1. Arrange
        RGBAImageCompressed image = new RGBAImageCompressed();
        // Indexes of the first four pixels: 0, 1, 2, 3
        image.initCompressed(4, 4, RGBAImageCompressed.COMPRESSION_DXT1,
            dxt1Block(0xF800, 0x001F, 0xE4, 0));

        // Action
        byte[] rgba = image.decompressToRgba();

        // Assert
        assertThat(rgba).hasSize(4 * 4 * 4);
        assertThat(pixel(rgba, 0)).containsExactly(255, 0, 0, 255);
        assertThat(pixel(rgba, 1)).containsExactly(0, 0, 255, 255);
        assertThat(pixel(rgba, 2)).containsExactly(170, 0, 85, 255);
        assertThat(pixel(rgba, 3)).containsExactly(85, 0, 170, 255);
        assertThat(pixel(rgba, 15)).containsExactly(255, 0, 0, 255);
    }

    @Test
    void given_dxt1BlockWithTransparency_when_decompressed_then_halfwayAndTransparentBlack()
    {
        // 1. Arrange
        RGBAImageCompressed image = new RGBAImageCompressed();
        image.initCompressed(2, 2, RGBAImageCompressed.COMPRESSION_DXT1,
            dxt1Block(0x001F, 0xF800, 0x04, 0x0E));

        // Action
        byte[] rgba = image.decompressToRgba();

        // Assert
        // A 2 x 2 image takes the upper left pixels of the block
        assertThat(rgba).hasSize(2 * 2 * 4);
        assertThat(pixel(rgba, 0)).containsExactly(0, 0, 255, 255);
        assertThat(pixel(rgba, 1)).containsExactly(255, 0, 0, 255);
        assertThat(pixel(rgba, 2)).containsExactly(127, 0, 127, 255);
        assertThat(pixel(rgba, 3)).containsExactly(0, 0, 0, 0);
    }

    @Test
    void given_dxt3Block_when_decompressed_then_explicitFourBitAlpha()
    {
        // 1. Arrange
        byte[] block = new byte[16];
        block[0] = 0x0F;
        System.arraycopy(dxt1Block(0xF800, 0x001F, 0, 0), 0, block, 8, 8);
        RGBAImageCompressed image = new RGBAImageCompressed();
        image.initCompressed(4, 4, RGBAImageCompressed.COMPRESSION_DXT3, block);

        // Action
        byte[] rgba = image.decompressToRgba();

        // Assert
        assertThat(pixel(rgba, 0)).containsExactly(255, 0, 0, 255);
        assertThat(pixel(rgba, 1)).containsExactly(255, 0, 0, 0);
    }

    @Test
    void given_dxt5Block_when_decompressed_then_interpolatedAlpha()
    {
        // 1. Arrange
        byte[] block = new byte[16];
        block[0] = (byte)200;
        block[1] = 100;
        // Alpha indexes of the first two pixels: 1, 2
        block[2] = 0x11;
        System.arraycopy(dxt1Block(0xF800, 0x001F, 0, 0), 0, block, 8, 8);
        RGBAImageCompressed image = new RGBAImageCompressed();
        image.initCompressed(4, 4, RGBAImageCompressed.COMPRESSION_DXT5, block);

        // Action
        byte[] rgba = image.decompressToRgba();

        // Assert
        assertThat(pixel(rgba, 0)[3]).isEqualTo(100);
        assertThat(pixel(rgba, 1)[3]).isEqualTo((6 * 200 + 100) / 7);
        assertThat(pixel(rgba, 2)[3]).isEqualTo(200);
    }

    @Test
    void given_unknownFormat_when_decompressed_then_isNull()
    {
        // 1. Arrange
        RGBAImageCompressed image = new RGBAImageCompressed();
        image.initCompressed(4, 4, RGBAImageCompressed.COMPRESSION_UNKNOWN, BLOCK);

        // Action
        byte[] rgba = image.decompressToRgba();

        // Assert
        assertThat(rgba).isNull();
    }

    /// S3TC: with the first alpha not greater, four steps of fifths, 0 and 255
    @Test
    void given_dxt5BlockWithIncreasingAlpha_when_decompressed_then_fifthsAndTheLimits()
    {
        // 1. Arrange
        byte[] block = new byte[16];
        block[0] = 50;
        block[1] = 100;
        // Alpha indexes of the first eight pixels: 0 to 7, of 3 bits each
        block[2] = (byte)0x88;
        block[3] = (byte)0xC6;
        block[4] = (byte)0xFA;
        System.arraycopy(dxt1Block(0xF800, 0x001F, 0, 0), 0, block, 8, 8);
        RGBAImageCompressed image = new RGBAImageCompressed();
        image.initCompressed(4, 4, RGBAImageCompressed.COMPRESSION_DXT5, block);
        int[] expected = {50, 100, 60, 70, 80, 90, 0, 255};

        // Action
        byte[] rgba = image.decompressToRgba();

        // Assert
        for ( int i = 0; i < expected.length; i++ ) {
            assertThat(rgba[4 * i + 3] & 0xFF).as("pixel %d", i).isEqualTo(expected[i]);
        }
    }
}
