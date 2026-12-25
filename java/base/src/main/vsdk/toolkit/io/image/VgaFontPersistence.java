package vsdk.toolkit.io.image;

import java.io.IOException;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.media.font.VgaFont;

/**
Reads the fonts of the text mode of the VGA in the raw format of its BIOS
(the files .F08, .F14, .F16 ...): the rows of the 256 glyphs, glyph
after glyph, one byte for each row, so that the height of the glyphs is the
length of the font over 256.
*/
public final class VgaFontPersistence
{
    public static final int MAXIMUM_GLYPH_HEIGHT = 32;
    private static final String FONT_TYPE = "vsdk.toolkit.media.font.VgaFont";

    private VgaFontPersistence()
    {
    }

    /**
    The font of the next length bytes. Throws IOException when length is not
    that of a font of 1 to MAXIMUM_GLYPH_HEIGHT rows, or the font can not be
    read.
    */
    /// OWN (return): new object; the caller holds it.
    public static VgaFont importFont(PersistenceElement in, int length) throws IOException
    {
        final int glyphHeight = length / VgaFont.GLYPHS;
        if ( length % VgaFont.GLYPHS != 0 || glyphHeight < 1 || glyphHeight > MAXIMUM_GLYPH_HEIGHT ) {
            throw new IOException("VgaFontPersistence: " + length + " bytes are not a font");
        }
        byte[] rows = new byte[length];
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel labelRef = in.startLabel(FONT_TYPE, "font");
        try {
            in.readBytes(rows, 0, length);
        }
        catch ( IOException e ) {
            throw new IOException("VgaFontPersistence: can not read the font", e);
        }
        finally {
            in.endLabel(labelRef);
        }
        return new VgaFont(rows, glyphHeight);
    }
}
