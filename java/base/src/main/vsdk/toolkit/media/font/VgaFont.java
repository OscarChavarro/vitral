package vsdk.toolkit.media.font;

/**
A font of the text mode of the VGA, as its BIOS keeps it: one glyph
for each of the 256 characters of the code page of the screen, each one
GLYPH_WIDTH pixels wide and of the same height, one byte for each row of a
glyph, its left pixel in the high bit.
*/
public class VgaFont
{
    public static final int GLYPHS = 256;
    public static final int GLYPH_WIDTH = 8;

    private final byte[] rows;
    private final int glyphHeight;

    /**
    rows has the glyphHeight rows of each of the GLYPHS glyphs, from the top
    one, glyph after glyph
    */
    public VgaFont(byte[] inRows, int inGlyphHeight)
    {
        if ( inGlyphHeight <= 0 || inRows.length != GLYPHS * inGlyphHeight ) {
            throw new IllegalArgumentException("VgaFont: " + inRows.length +
                " bytes are not " + GLYPHS + " glyphs of " + inGlyphHeight + " rows");
        }
        rows = inRows.clone();
        glyphHeight = inGlyphHeight;
    }

    public int getGlyphHeight()
    {
        return glyphHeight;
    }

    /**
    The row y of the glyph of the character, from the top one: the bit 7 is
    its left pixel
    */
    public int getRow(int character, int y)
    {
        return rows[character * glyphHeight + y] & 0xFF;
    }

    /**
    Tells whether the pixel of the column x and the row y of the glyph of the
    character is drawn with the color of the character
    */
    public boolean isSet(int character, int x, int y)
    {
        return (getRow(character, y) & (0x80 >> x)) != 0;
    }
}
