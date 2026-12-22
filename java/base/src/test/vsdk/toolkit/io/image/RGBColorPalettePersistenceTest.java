package vsdk.toolkit.io.image;

import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.io.Reader;
import java.io.StringReader;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.media.palette.RGBColorPalette;

import static org.assertj.core.api.Assertions.assertThat;

/**
Palettes read from GIMP texts and from raw bytes, with components from 0 to 1.
*/
class RGBColorPalettePersistenceTest
{
    /// The colors as "r g b" lines, with the components scaled to bytes
    private static String described(RGBColorPalette palette)
    {
        StringBuilder text = new StringBuilder();
        for ( int i = 0; i < palette.size(); i++ ) {
            text.append(Math.round(palette.getColorAt(i).getR() * 255)).append(" ")
                .append(Math.round(palette.getColorAt(i).getG() * 255)).append(" ")
                .append(Math.round(palette.getColorAt(i).getB() * 255)).append("\n");
        }
        return text.toString();
    }

    @Test
    void given_gimpPalette_when_importing_then_readsTheLinesThatStartWithThreeNumbers()
    {
        // 1. Arrange
        String text = "GIMP Palette\n" +
            "Name: Test 2\n" +
            "Columns: 3\n" +
            "# 1 2 3\n" +
            "255 0 0\tRed\n" +
            "  0,128 , 255 Sky 2\n" +
            "51 102 153 204\n" +
            "12 34\n";

        // Action
        RGBColorPalette palette = RGBColorPalettePersistence.importGimpPalette(
            new StringReader(text));

        // Assert
        assertThat(described(palette)).isEqualTo("255 0 0\n0 128 255\n51 102 153\n");
        assertThat(palette.getColorAt(2).getR()).isEqualTo(0.2);
    }

    @Test
    void given_readerThatFails_when_importingAGimpPalette_then_keepsTheColorsRead()
    {
        // 1. Arrange
        Reader failing = new Reader() {
            private final StringReader start = new StringReader("10 20 30\n40 50");

            @Override
            public int read(char[] buffer, int offset, int length) throws IOException
            {
                int count = start.read(buffer, offset, length);
                if ( count < 0 ) {
                    throw new IOException("broken");
                }
                return count;
            }

            @Override
            public void close()
            {
            }
        };

        // Action
        RGBColorPalette palette = RGBColorPalettePersistence.importGimpPalette(failing);

        // Assert
        assertThat(described(palette)).isEqualTo("10 20 30\n");
    }

    @Test
    void given_rawBytes_when_importing_then_readsAColorByTrioAndClosesTheStream()
        throws Exception
    {
        // 1. Arrange
        boolean[] closed = {false};
        ByteArrayInputStream source = new ByteArrayInputStream(new byte[] {
            (byte)255, 0, 51, 0, (byte)128, (byte)255, 7, 8}) {
            @Override
            public void close()
            {
                closed[0] = true;
            }
        };

        // Action
        RGBColorPalette palette = RGBColorPalettePersistence.importRawPalette(source);

        // Assert
        assertThat(described(palette)).isEqualTo("255 0 51\n0 128 255\n");
        assertThat(palette.getColorAt(0).getR()).isEqualTo(1.0);
        assertThat(closed[0]).isTrue();
    }
}
