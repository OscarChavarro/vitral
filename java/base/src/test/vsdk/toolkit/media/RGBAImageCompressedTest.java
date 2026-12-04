package vsdk.toolkit.media;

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
}
