package vsdk.toolkit.media.image;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.memoryManagement.CountingArrayAllocator;
import vsdk.toolkit.common.memoryManagement.HeapArrayAllocator;

import static org.assertj.core.api.Assertions.assertThat;

class RGBImageUncompressedTest
{
    private static final int WIDTH = 3;
    private static final int HEIGHT = 2;

    /// Image whose bytes are all different
    private static RGBImageUncompressed numbered()
    {
        final RGBImageUncompressed image = new RGBImageUncompressed();
        image.setRawImage(WIDTH, HEIGHT, numberedBytes());
        return image;
    }

    private static byte[] numberedBytes()
    {
        final byte[] bytes = new byte[WIDTH * HEIGHT * 3];
        for ( int i = 0; i < bytes.length; i++ ) {
            bytes[i] = (byte)(200 + i);
        }
        return bytes;
    }

    @ParameterizedTest
    @ValueSource(booleans = {true, false})
    void given_positiveSize_when_initialized_then_itIsReady(boolean isFilled)
    {
        // 1. Arrange
        final RGBImageUncompressed image = new RGBImageUncompressed();

        // Action
        final boolean isInitialized = isFilled ?
            image.init(WIDTH, HEIGHT) : image.initNoFill(WIDTH, HEIGHT);

        // Assert
        assertThat(isInitialized).isTrue();
        assertThat(image.getXSize()).isEqualTo(WIDTH);
        assertThat(image.getYSize()).isEqualTo(HEIGHT);
        assertThat(image.getRawImage()).hasSize(WIDTH * HEIGHT * 3);
    }

    @Test
    void given_negativeSize_when_initialized_then_itIsReported()
    {
        // 1. Arrange
        final RGBImageUncompressed image = new RGBImageUncompressed();

        // Action
        final boolean isInitialized = image.init(-WIDTH, HEIGHT);
        final boolean isInitializedNoFill = image.initNoFill(WIDTH, -HEIGHT);

        // Assert
        assertThat(isInitialized).isFalse();
        assertThat(isInitializedNoFill).isFalse();
    }

    @Test
    void given_usedImage_when_init_then_itIsBlackWithTheNewSize()
    {
        // 1. Arrange
        final RGBImageUncompressed image = numbered();

        // Action
        image.init(2, 5);

        // Assert
        assertThat(image.getXSize()).isEqualTo(2);
        assertThat(image.getYSize()).isEqualTo(5);
        assertThat(image.getRawImage()).containsOnly(0).hasSize(10 * 3);
    }

    @Test
    void given_sameSize_when_initNoFill_then_theBufferIsReused()
    {
        // 1. Arrange
        final CountingArrayAllocator allocator = new CountingArrayAllocator();
        final RGBImageUncompressed image = new RGBImageUncompressed();
        image.setArrayAllocator(allocator);
        image.initNoFill(WIDTH, HEIGHT);

        // Action
        image.initNoFill(WIDTH, HEIGHT);
        final int allocationsWithSameSize = allocator.getAllocations();
        image.initNoFill(HEIGHT, WIDTH);

        // Assert
        assertThat(allocationsWithSameSize).isEqualTo(1);
        assertThat(allocator.getAllocations()).isEqualTo(2);
    }

    @Test
    void given_pixelWritten_when_readInEveryWay_then_onlyThatPixelChanged()
    {
        // 1. Arrange
        final RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(WIDTH, HEIGHT);
        final RGBPixel read = new RGBPixel();

        // Action
        image.putPixel(2, 0, (byte)10, (byte)20, (byte)250);
        image.getPixelRgb(2, 0, read);

        // Assert
        assertThat(read).hasToString("<10, 20, 250>");
        assertThat(image.getPixelRgb(2, 0)).hasToString("<10, 20, 250>");
        assertThat(image.getPixel(2, 0)).hasToString("<10, 20, 250>");
        for ( int y = 0; y < HEIGHT; y++ ) {
            for ( int x = 0; x < WIDTH; x++ ) {
                if ( x != 2 || y != 0 ) {
                    assertThat(image.getPixelRgb(x, y).isBlack()).isTrue();
                }
            }
        }
    }

    @Test
    void given_pixelObject_when_putPixel_then_itsValuesAreCopied()
    {
        // 1. Arrange
        final RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(WIDTH, HEIGHT);
        final RGBPixel pixel = new RGBPixel();
        pixel.r = 1;
        pixel.g = 2;
        pixel.b = 3;

        // Action
        image.putPixel(1, 1, pixel);
        pixel.r = 99;

        // Assert
        assertThat(image.getPixel(1, 1)).hasToString("<1, 2, 3>");
    }

    @Test
    void given_image_when_putPixelRgb_then_itIsTheSameAsPutPixel()
    {
        // 1. Arrange
        final RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(WIDTH, HEIGHT);
        final RGBPixel pixel = new RGBPixel();
        pixel.importFromColorRgb(new ColorRgb(1, 0, 1));

        // Action
        image.putPixelRgb(0, 1, pixel);

        // Assert
        assertThat(image.getPixel(0, 1)).hasToString("<255, 0, 255>");
    }

    @Test
    void given_image_when_convertedToRgba_then_colorsAreKeptOpaque()
    {
        // 1. Arrange
        final RGBImageUncompressed image = numbered();

        // Action
        final RGBAImageUncompressed converted = image.cloneToRgba();

        // Assert
        for ( int y = 0; y < HEIGHT; y++ ) {
            for ( int x = 0; x < WIDTH; x++ ) {
                assertThat(converted.getPixelRgb(x, y))
                    .hasToString(image.getPixelRgb(x, y).toString());
                assertThat(converted.getPixel(x, y).a & 0xFF).isEqualTo(255);
            }
        }
        assertThat(converted.exportToRgbImage().getRawImage()).isEqualTo(numberedBytes());
    }

    @Test
    void given_image_when_movedToOtherAllocator_then_pixelsAreKept()
    {
        // 1. Arrange
        final RGBImageUncompressed image = numbered();
        final CountingArrayAllocator allocator = new CountingArrayAllocator();
        final Object initialAllocator = image.getArrayAllocator();

        // Action
        image.setArrayAllocator(allocator);

        // Assert
        assertThat(initialAllocator).isSameAs(HeapArrayAllocator.getInstance());
        assertThat(image.getArrayAllocator()).isSameAs(allocator);
        assertThat(allocator.getLastLength()).isEqualTo(WIDTH * HEIGHT * 3);
        assertThat(image.getRawImage()).isEqualTo(numberedBytes());
    }

    @Test
    void given_image_when_cloned_then_theCopyIsIndependent() throws Exception
    {
        // 1. Arrange
        final RGBImageUncompressed image = numbered();

        // Action
        final RGBImageUncompressed copy = image.clone();
        image.putPixel(0, 0, (byte)0, (byte)0, (byte)0);

        // Assert
        assertThat(copy.getXSize()).isEqualTo(WIDTH);
        assertThat(copy.getYSize()).isEqualTo(HEIGHT);
        assertThat(copy.getRawImage()).isEqualTo(numberedBytes());
    }

    @Test
    void given_image_when_serialized_then_itIsRestored() throws Exception
    {
        // 1. Arrange
        final RGBImageUncompressed image = numbered();
        final ByteArrayOutputStream bytes = new ByteArrayOutputStream();

        // Action
        try ( ObjectOutputStream writer = new ObjectOutputStream(bytes) ) {
            writer.writeObject(image);
        }
        final RGBImageUncompressed restored;
        try ( ObjectInputStream reader = new ObjectInputStream(
                  new ByteArrayInputStream(bytes.toByteArray())) ) {
            restored = (RGBImageUncompressed)reader.readObject();
        }

        // Assert
        assertThat(restored.getXSize()).isEqualTo(WIDTH);
        assertThat(restored.getYSize()).isEqualTo(HEIGHT);
        assertThat(restored.getRawImage()).isEqualTo(numberedBytes());
        assertThat(restored.getPixel(2, 0)).hasToString(image.getPixel(2, 0).toString());
    }

    @Test
    void given_detachedImage_when_usedAgain_then_itNeedsANewBuffer()
    {
        // 1. Arrange
        final RGBImageUncompressed image = numbered();
        final CountingArrayAllocator allocator = new CountingArrayAllocator();

        // Action
        image.dettach();
        image.dettach();
        image.setArrayAllocator(allocator);
        final int allocationsOfDetachedImage = allocator.getAllocations();
        final boolean isInitialized = image.initNoFill(WIDTH, HEIGHT);

        // Assert
        assertThat(allocationsOfDetachedImage).isZero();
        assertThat(isInitialized).isTrue();
        assertThat(allocator.getAllocations()).isEqualTo(1);
    }

    @Test
    void given_images_when_getSizeInBytes_then_itGrowsWithThePixels()
    {
        // 1. Arrange
        final RGBImageUncompressed image = numbered();

        // Action
        final int difference = image.getSizeInBytes() - new RGBImageUncompressed().getSizeInBytes();

        // Assert
        assertThat(difference).isEqualTo(image.getRawImageSizeInBytes());
    }

    /// The sizes are stored in 16 bits, without sign
    @Test
    void given_imageWiderThanAShort_when_serialized_then_itIsRestored() throws Exception
    {
        // 1. Arrange
        final int width = 40000;
        final RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(width, 1);
        image.putPixel(width - 1, 0, (byte)10, (byte)20, (byte)30);
        final ByteArrayOutputStream bytes = new ByteArrayOutputStream();

        // Action
        try ( ObjectOutputStream writer = new ObjectOutputStream(bytes) ) {
            writer.writeObject(image);
        }
        final RGBImageUncompressed restored;
        try ( ObjectInputStream reader = new ObjectInputStream(
                  new ByteArrayInputStream(bytes.toByteArray())) ) {
            restored = (RGBImageUncompressed)reader.readObject();
        }

        // Assert
        assertThat(restored.getXSize()).isEqualTo(width);
        assertThat(restored.getYSize()).isEqualTo(1);
        assertThat(restored.getPixelRgb(width - 1, 0)).hasToString("<10, 20, 30>");
    }
}
