package vsdk.toolkit.io.image;

import java.io.IOException;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.font.VgaFont;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
The fonts of the VGA in the raw format of its BIOS.
*/
class VgaFontPersistenceTest
{
    /** A font of 256 glyphs of height rows, all empty but the row y of 'A', with its left and right pixels. */
    static byte[] fontOf(int height, int y)
    {
        byte[] rows = new byte[VgaFont.GLYPHS * height];
        rows['A' * height + y] = (byte)0x81;
        return rows;
    }

    @Test
    void given_fontOf16Rows_when_read_then_itsGlyphs() throws IOException
    {
        // Arrange
        byte[] rows = fontOf(16, 5);

        // Action
        VgaFont font = VgaFontPersistence.importFont(FilePersistenceElement.ofBytes(rows), rows.length);

        // Assert
        assertThat(font.getGlyphHeight()).isEqualTo(16);
        assertThat(font.getRow('A', 5)).isEqualTo(0x81);
        assertThat(font.isSet('A', 0, 5)).isTrue();
        assertThat(font.isSet('A', 7, 5)).isTrue();
        assertThat(font.isSet('A', 1, 5)).isFalse();
        assertThat(font.isSet('A', 0, 4)).isFalse();
        assertThat(font.isSet('B', 0, 5)).isFalse();
    }

    @Test
    void given_lengthThatIsNotAFont_when_read_then_fails()
    {
        // Arrange
        byte[] rows = new byte[VgaFont.GLYPHS * 16 + 1];

        // Action and assert
        assertThatThrownBy(() -> VgaFontPersistence.importFont(FilePersistenceElement.ofBytes(rows), rows.length))
            .isInstanceOf(IOException.class);
        assertThatThrownBy(() -> VgaFontPersistence.importFont(FilePersistenceElement.ofBytes(new byte[0]), 0))
            .isInstanceOf(IOException.class);
    }
}
