package vsdk.toolkit.media.font;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class VgaFontTest
{
    /// The row `y` of the glyph `c` is the byte `c + y`
    private static byte[] numberedRows(int count, int glyphHeight)
    {
        final byte[] rows = new byte[count];
        for ( int i = 0; i < count; i++ ) {
            rows[i] = (byte)(i / glyphHeight + i % glyphHeight);
        }
        return rows;
    }

    @Test
    void given_rows_when_read_then_theLeftPixelIsTheHighestBit()
    {
        // 1. Arrange
        final VgaFont font = new VgaFont(numberedRows(256 * 8, 8), 8);

        // Action / Assert
        assertThat(font.getGlyphHeight()).isEqualTo(8);
        assertThat(font.getRow(0, 0)).isZero();
        assertThat(font.getRow(65, 7)).isEqualTo(72);
        assertThat(font.getRow(255, 0)).isEqualTo(255);
        // 129 = 10000001b
        assertThat(font.isSet(129, 0, 0)).isTrue();
        assertThat(font.isSet(129, 1, 0)).isFalse();
        assertThat(font.isSet(129, 6, 0)).isFalse();
        assertThat(font.isSet(129, 7, 0)).isTrue();
    }

    @Test
    void given_wrongNumberOfRows_when_created_then_itIsRejected()
    {
        // Action / Assert
        assertThatThrownBy(() -> new VgaFont(numberedRows(256 * 8 - 1, 8), 8))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> new VgaFont(numberedRows(256 * 8, 8), 16))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> new VgaFont(numberedRows(0, 8), 0))
            .isInstanceOf(IllegalArgumentException.class);
    }
}
