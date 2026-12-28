package vsdk.toolkit.media.image;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
The images of any number of bytes by pixel, and the reductions that make the
levels of a mipmap.
*/
class ImageOperationsTest
{
    /// An image whose bytes in memory are the given ones
    private static Image createImage(int bytesPerPixel, int width, int height, int... bytes)
    {
        final Image image = ImageOperations.createImage(bytesPerPixel, width, height);
        for ( int i = 0; i < bytes.length; i++ ) {
            image.getRawImageDirectBuffer().put(i, (byte)bytes[i]);
        }
        return image;
    }

    private static int[] bytesOf(Image image)
    {
        final int[] bytes = new int[image.getXSize() * image.getYSize() * image.getBytesPerPixel()];
        for ( int i = 0; i < bytes.length; i++ ) {
            bytes[i] = image.getRawImageDirectBuffer().get(i) & 0xff;
        }
        return bytes;
    }

    @Test
    void given_eachNumberOfBytes_when_createImage_then_itsKindHasThatNumberAndZeros()
    {
        for ( int bytesPerPixel = 1; bytesPerPixel <= 4; bytesPerPixel++ ) {
            // Action
            final Image image = ImageOperations.createImage(bytesPerPixel, 3, 2);

            // Assert
            assertThat(image).isNotNull();
            assertThat(image.getXSize()).isEqualTo(3);
            assertThat(image.getYSize()).isEqualTo(2);
            assertThat(image.getBytesPerPixel()).isEqualTo(bytesPerPixel);
            assertThat(image.isRawImageFromTop()).isEqualTo(bytesPerPixel == 1);
            assertThat(bytesOf(image)).isEqualTo(new int[6 * bytesPerPixel]);
        }
        assertThat(ImageOperations.createImage(0, 3, 2)).isNull();
        assertThat(ImageOperations.createImage(5, 3, 2)).isNull();
    }

    @Test
    void given_grayAndAlpha_when_pixelsArePut_then_memoryBeginsWithTheBottomRow()
    {
        // 1. Arrange
        final GrayAlphaImageUncompressed image = new GrayAlphaImageUncompressed();
        image.init(1, 2);

        // Action
        image.putPixel(0, 0, (byte)10, (byte)20);
        image.putPixel(0, 1, (byte)30, (byte)40);
        final RGBPixel pixel = new RGBPixel();
        image.getPixelRgb(0, 1, pixel);

        // Assert
        assertThat(bytesOf(image)).containsExactly(30, 40, 10, 20);
        assertThat((int)image.getGray(0, 0)).isEqualTo(10);
        assertThat((int)image.getAlpha(0, 0)).isEqualTo(20);
        assertThat((int)pixel.getR()).isEqualTo(30);
        assertThat((int)pixel.getG()).isEqualTo(30);
        assertThat((int)pixel.getB()).isEqualTo(30);
    }

    @Test
    void given_threeRows_when_reversed_then_theMiddleOneStays()
    {
        // 1. Arrange
        final Image image = createImage(2, 1, 3, 1, 2, 3, 4, 5, 6);

        // Action
        final Image reversed = ImageOperations.createReversed(image);
        ImageOperations.reverseRows(image);

        // Assert
        assertThat(bytesOf(reversed)).containsExactly(5, 6, 3, 4, 1, 2);
        assertThat(bytesOf(image)).isEqualTo(bytesOf(reversed));
    }

    @Test
    void given_meansWithFractions_when_halved_then_eachRoundingIsApplied()
    {
        // 1. Arrange: sums of 6 and 7 in each channel
        final Image image = createImage(2, 2, 2, 1, 1, 2, 2, 1, 2, 2, 2);

        // Action
        final Image down = ImageOperations.halve(image, ImageOperations.Rounding.DOWN);
        final Image nearest = ImageOperations.halve(image, ImageOperations.Rounding.NEAREST);

        // Assert
        assertThat(bytesOf(down)).containsExactly(1, 1);
        assertThat(bytesOf(nearest)).containsExactly(2, 2);
    }

    @Test
    void given_sidesOfOneOrOdd_when_halved_then_theLastRowOrColumnIsNotUsed()
    {
        // 1. Arrange
        final Image row = createImage(1, 5, 1, 10, 20, 30, 50, 255);
        final Image column = createImage(1, 1, 3, 10, 20, 255);

        // Action
        final Image smallerRow = ImageOperations.halve(row, ImageOperations.Rounding.NEAREST);
        final Image smallerColumn = ImageOperations.halve(column, ImageOperations.Rounding.NEAREST);

        // Assert
        assertThat(bytesOf(smallerRow)).containsExactly(15, 40);
        assertThat(smallerRow.getYSize()).isEqualTo(1);
        assertThat(bytesOf(smallerColumn)).containsExactly(15);
    }

    @Test
    void given_rgba_when_flipped_then_eachDirectionIsReversedAlone()
    {
        // 1. Arrange
        final RGBAImageUncompressed rgba = (RGBAImageUncompressed)createImage(4, 2, 1, 1, 2, 3, 4, 5, 6, 7, 8);

        // Action
        final RGBAImageUncompressed across = ImageOperations.flipHorizontally(rgba);
        final RGBAImageUncompressed over = ImageOperations.flipVertically(rgba);

        // Assert
        assertThat(bytesOf(across)).containsExactly(5, 6, 7, 8, 1, 2, 3, 4);
        assertThat(bytesOf(over)).isEqualTo(bytesOf(rgba));
    }
}
