package vsdk.toolkit.media.image;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.memoryManagement.CountingArrayAllocator;
import vsdk.toolkit.common.memoryManagement.HeapArrayAllocator;
import vsdk.toolkit.media.palette.RGBColorPalette;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class ZBufferTest
{
    /// Depths from -1 to 1.5, two of them out of the range of the exported images
    private static final float[] DEPTHS = {-1.0f, 0.0f, 0.4f, 0.6f, 1.0f, 1.5f};

    private ZBuffer buffer;

    @BeforeEach
    void createBuffer()
    {
        buffer = new ZBuffer(3, 2);
        buffer.setZBuffer(DEPTHS);
    }

    private static double exported(int i)
    {
        return Math.max(0.0, Math.min(1.0, DEPTHS[i]));
    }

    @Test
    void given_newBuffer_when_depthIsSet_then_onlyThatPositionChanges()
    {
        // 1. Arrange
        final ZBuffer empty = new ZBuffer(3, 2);

        // Action
        empty.setZ(2, 1, 0.5f);

        // Assert
        assertThat(empty.getZBuffer()).containsExactly(0, 0, 0, 0, 0, 0.5f);
        assertThat(empty.getZ(2, 1)).isEqualTo(0.5f);
        assertThat(empty.getXSize()).isEqualTo(3);
        assertThat(empty.getYSize()).isEqualTo(2);
    }

    @Test
    void given_rawDepths_when_created_then_rowsAreInInverseOrder()
    {
        // Action
        final ZBuffer created = new ZBuffer(new float[] {1, 2, 3, 4, 5, 6}, 2, 3);

        // Assert
        assertThat(created.getZBuffer()).containsExactly(5, 6, 3, 4, 1, 2);
        assertThat(created.getZ(1, 0)).isEqualTo(6);
        assertThat(created.getZ(0, 2)).isEqualTo(1);
    }

    @Test
    void given_rawDepths_when_setZBuffer_then_theyAreCopiedInTheSameOrder()
    {
        // 1. Arrange
        final float[] depths = DEPTHS.clone();

        // Action
        buffer.setZBuffer(depths);
        depths[0] = 99;

        // Assert
        assertThat(buffer.getZBuffer()).containsExactly(DEPTHS);
    }

    @Test
    void given_depths_when_exportIndexedColorImage_then_theyAreClampedGrayLevels()
    {
        // Action
        final IndexedColorImageUncompressed image = buffer.exportIndexedColorImage();

        // Assert
        assertThat(image.getXSize()).isEqualTo(3);
        assertThat(image.getYSize()).isEqualTo(2);
        for ( int i = 0; i < DEPTHS.length; i++ ) {
            assertThat((double)image.getPixel(i % 3, i / 3))
                .isCloseTo(255.0 * exported(i), within(1.0));
        }
    }

    @Test
    void given_palette_when_exportedWithColors_then_depthIsItsParameter()
    {
        // 1. Arrange
        // From red at depth 0 to blue at depth 1, both at half intensity
        final RGBColorPalette palette = new RGBColorPalette();
        palette.init(0);
        palette.addColor(0.5, 0.0, 0.0);
        palette.addColor(0.0, 0.0, 0.5);

        // Action
        final RGBImageUncompressed opaque = buffer.exportRGBImage(palette);
        final RGBAImageUncompressed withAlpha = buffer.exportRGBAImage(palette);

        // Assert
        for ( int i = 0; i < DEPTHS.length; i++ ) {
            final RGBPixel pixel = opaque.getPixel(i % 3, i / 3);
            assertThat((double)(pixel.getR() & 0xFF))
                .isCloseTo(127.5 * (1 - exported(i)), within(1.0));
            assertThat(pixel.getG()).isZero();
            assertThat((double)(pixel.getB() & 0xFF)).isCloseTo(127.5 * exported(i), within(1.0));
            assertThat(withAlpha.getPixelRgb(i % 3, i / 3)).hasToString(pixel.toString());
            assertThat(withAlpha.getPixel(i % 3, i / 3).getA() & 0xFF).isEqualTo(255);
        }
    }

    @Test
    void given_buffer_when_movedToOtherAllocator_then_depthsAreKept()
    {
        // 1. Arrange
        final CountingArrayAllocator allocator = new CountingArrayAllocator();
        final Object initialAllocator = buffer.getArrayAllocator();

        // Action
        buffer.setArrayAllocator(allocator);

        // Assert
        assertThat(initialAllocator).isSameAs(HeapArrayAllocator.getInstance());
        assertThat(buffer.getArrayAllocator()).isSameAs(allocator);
        assertThat(allocator.getLastLength()).isEqualTo(6);
        assertThat(buffer.getZBuffer()).containsExactly(DEPTHS);
        assertThat(buffer.getSizeInBytes() - new ZBuffer(0, 0).getSizeInBytes()).isEqualTo(24);
    }

    @Test
    void given_fullIntensityPalette_when_exportedWithColors_then_itDoesNotOverflowToBlack()
    {
        // 1. Arrange
        // From black at depth 0 to white at depth 1
        final RGBColorPalette palette = new RGBColorPalette();
        palette.init(2);

        // Action
        final RGBImageUncompressed opaque = buffer.exportRGBImage(palette);
        final RGBAImageUncompressed withAlpha = buffer.exportRGBAImage(palette);

        // Assert
        assertThat(opaque.getPixelRgb(1, 0)).hasToString("<0, 0, 0>");
        assertThat(opaque.getPixelRgb(1, 1)).hasToString("<255, 255, 255>");
        assertThat(opaque.getPixelRgb(2, 1)).hasToString("<255, 255, 255>");
        assertThat(withAlpha.getPixel(1, 1)).hasToString("<255, 255, 255 / (255)>");
    }
}
