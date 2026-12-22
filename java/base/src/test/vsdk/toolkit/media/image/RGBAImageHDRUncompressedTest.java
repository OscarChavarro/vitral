package vsdk.toolkit.media.image;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class RGBAImageHDRUncompressedTest
{
    private static RGBAPixelHDR pixel(int r, int g, int b, int a)
    {
        final RGBAPixelHDR pixel = new RGBAPixelHDR();
        pixel.r = (char)r;
        pixel.g = (char)g;
        pixel.b = (char)b;
        pixel.a = (char)a;
        return pixel;
    }

    @Test
    void given_16BitPixels_when_stored_then_theirFullRangeIsKept()
    {
        // 1. Arrange
        final RGBAImageHDRUncompressed image = new RGBAImageHDRUncompressed();
        image.allocate(3, 2);
        final RGBAPixelHDR written = pixel(65535, 32768, 256, 1);

        // Action
        image.setPixel(2, 1, written);
        written.r = 0;

        // Assert
        assertThat(image.getXSize()).isEqualTo(3);
        assertThat(image.getYSize()).isEqualTo(2);
        for ( int y = 0; y < 2; y++ ) {
            for ( int x = 0; x < 3; x++ ) {
                final RGBAPixelHDR read = pixel(7, 7, 7, 7);
                image.getPixel(x, y, read);
                assertThat(read).usingRecursiveComparison().isEqualTo(
                    x == 2 && y == 1 ? pixel(65535, 32768, 256, 1) : pixel(0, 0, 0, 0));
            }
        }
    }
}
