package vsdk.toolkit.media.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.RGBAPixel;
import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of DoomPicture, with their helpers.
*/
class DoomPictureTest
{
    static ArrayList<Integer> bytesOf(int[] values, int count)
    {
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        for ( int i = 0; i < count; i++ ) {
            bytes.add(values[i] & 0xFF);
        }
        return bytes;
    }

    @Test
    void isEmptyWithoutTexels()
    {
        // Arrange
        final DoomPicture empty = new DoomPicture();

        // Action and assert
        expectTrue(empty.isEmpty());
        expectFalse(empty.hasTransparency());
        expectEq(0, empty.getWidth());
    }

    @Test
    void exportsTheColorsOfItsTexelsAndBlackForTheTransparentOnes()
    {
        // Arrange: two texels of the color 1 and a transparent one, with a palette whose color 1 is (255, 128, 0)
        final int[] indexes = { 1, 7, 1 };
        final int[] opaque = { 1, 0, 1 };
        final DoomPicture picture = new DoomPicture(3, 1, 0, 0, bytesOf(indexes, 3), bytesOf(opaque, 3));
        RGBColorPalette palette = new RGBColorPalette();
        palette.setColorAt(1, 1.0, 128 / 255.0, 0.0);
        palette.setColorAt(7, 1.0, 1.0, 1.0);

        // Action
        RGBImageUncompressed image = picture.exportToRgbImage(palette);

        // Assert
        RGBPixel texel = new RGBPixel();
        image.getPixelRgb(0, 0, texel);
        expectEq(255, texel.getR() & 0xFF);
        expectEq(128, texel.getG() & 0xFF);
        expectEq(0, texel.getB() & 0xFF);
        image.getPixelRgb(1, 0, texel);
        expectEq(0, texel.getR() & 0xFF);
        expectEq(0, texel.getG() & 0xFF);
        expectTrue(picture.hasTransparency());
    }

    @Test
    void exportsItsTransparentTexelsWithoutAlpha()
    {
        // Arrange: a texel of the color 1 and a transparent one
        final int[] indexes = { 1, 7 };
        final int[] opaque = { 1, 0 };
        final DoomPicture picture = new DoomPicture(2, 1, 0, 0, bytesOf(indexes, 2), bytesOf(opaque, 2));
        RGBColorPalette palette = new RGBColorPalette();
        palette.setColorAt(1, 1.0, 128 / 255.0, 0.0);
        palette.setColorAt(7, 1.0, 1.0, 1.0);

        // Action
        RGBAImageUncompressed image = picture.exportToRgbaImage(palette);

        // Assert
        RGBAPixel texel = new RGBAPixel();
        image.getPixelRgba(0, 0, texel);
        expectEq(255, texel.getR() & 0xFF);
        expectEq(128, texel.getG() & 0xFF);
        expectEq(255, texel.getA() & 0xFF);
        image.getPixelRgba(1, 0, texel);
        expectEq(0, texel.getA() & 0xFF);
    }
}
