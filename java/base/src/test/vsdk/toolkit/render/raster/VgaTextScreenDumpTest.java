package vsdk.toolkit.render.raster;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;
import vsdk.toolkit.media.font.VgaFont;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
The image of a screen of text of the VGA, with a font of 2 rows in which the
glyph of 'A' has only its left pixel in its second row: the screen is all
spaces, gray on black, but a blinking 'A' yellow on blue in the column 79 of
the row 24.
*/
class VgaTextScreenDumpTest
{
    private static VgaFont createFont()
    {
        byte[] rows = new byte[VgaFont.GLYPHS * 2];
        rows['A' * 2 + 1] = (byte)0x80;
        return new VgaFont(rows, 2);
    }

    private static VgaTextScreenDump createDump()
    {
        byte[] bytes = new byte[VgaTextScreenDump.SIZE];
        for ( int i = 0; i < bytes.length; i += 2 ) {
            bytes[i] = ' ';
            bytes[i + 1] = 0x07;
        }
        final int cell = 2 * (24 * VgaTextScreenDump.COLUMNS + 79);
        bytes[cell] = 'A';
        bytes[cell + 1] = (byte)0x9E;
        return new VgaTextScreenDump(bytes);
    }

    private static int rgbAt(RGBImageUncompressed image, int x, int y)
    {
        RGBPixel p = image.getPixel(x, y);
        return ((p.getR() & 0xFF) << 16) | ((p.getG() & 0xFF) << 8) | (p.getB() & 0xFF);
    }

    @Test
    void given_dump_when_cellsRead_then_theirCharactersAndColors()
    {
        // Arrange
        VgaTextScreenDump dump = createDump();

        // Action and assert
        assertThat(dump.getCharacter(79, 24)).isEqualTo('A');
        assertThat(dump.getForeground(79, 24)).isEqualTo(0x0E);
        assertThat(dump.getBackground(79, 24)).isEqualTo(1);
        assertThat(dump.isBlinking(79, 24)).isTrue();
        assertThat(dump.getCharacter(0, 0)).isEqualTo(' ');
        assertThat(dump.isBlinking(0, 0)).isFalse();
        assertThatThrownBy(() -> new VgaTextScreenDump(new byte[3999]))
            .isInstanceOf(IllegalArgumentException.class);
    }

    @Test
    void given_dumpAndFont_when_imageComputed_then_glyphsInTheirColors()
    {
        // Arrange
        VgaTextScreenDump dump = createDump();
        VgaFont font = createFont();

        // Action
        RGBImageUncompressed shown = dump.computeImage(font, true);
        RGBImageUncompressed hidden = dump.computeImage(font, false);

        // Assert
        assertThat(shown.getXSize()).isEqualTo(640);
        assertThat(shown.getYSize()).isEqualTo(50);
        assertThat(rgbAt(shown, 632, 49)).isEqualTo(0xFFFF55);
        assertThat(rgbAt(shown, 632, 48)).isEqualTo(0x0000AA);
        assertThat(rgbAt(shown, 633, 49)).isEqualTo(0x0000AA);
        assertThat(rgbAt(shown, 0, 0)).isEqualTo(0x000000);
        assertThat(rgbAt(hidden, 632, 49)).isEqualTo(0x0000AA);
    }

    @Test
    void given_viewport_when_scaled_then_largestWholeFactorCentered()
    {
        // Action and assert
        assertThat(VgaTextScreenDump.getScale(640, 400, 1920, 1080)).isEqualTo(2);
        assertThat(VgaTextScreenDump.getScale(640, 400, 2560, 1600)).isEqualTo(4);
        assertThat(VgaTextScreenDump.getScale(640, 400, 500, 300)).isEqualTo(1);
        assertThat(VgaTextScreenDump.getOffset(640, 2, 1920)).isEqualTo(320);
        assertThat(VgaTextScreenDump.getOffset(400, 2, 1080)).isEqualTo(140);
        assertThat(VgaTextScreenDump.getOffset(640, 1, 500)).isEqualTo(-70);
    }
}
