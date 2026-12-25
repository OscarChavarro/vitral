package vsdk.toolkit.render;

// Java basic classes
import java.util.ArrayList;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

/**
Technology independent steps of the `LabelImageProvider`s:

- For providers that rasterize glyphs themselves (i.e. FreeType): the UTF-8
  decoding of the text (`decodeUtf8`), the size of the label
  (`calculateLabelWidth`, `calculateLabelHeight`, with a `MARGIN` around
  the text), the accumulation of the coverage of each glyph
  (`addGlyphCoverage`, maximum of the coverages, clipped to the label) and
  the composition of the coverage into an image of the text color whose
  alpha is the coverage (`composeCoverageImage`, rows flipped so the image
  starts at the bottom row).
- For providers that draw strings (i.e. Java2D): the passes of a bordered
  label: the text in the background color at `BORDER_PASS_OFFSETS`, then
  in the foreground color at `BORDER_FOREGROUND_OFFSET`, on an image
  `BORDER_GROWTH` pixels wider and higher than the text.
*/
public final class LabelImageComposer
{
    /// Pixels around the text of a rasterized label
    public static final int MARGIN = 2;
    /// Offsets (x, y) of the background passes of a bordered label
    public static final int[][] BORDER_PASS_OFFSETS = {
        { 0, 1 }, { 2, 1 }, { 1, 0 }, { 1, 2 }
    };
    /// Offset (x, y) of the foreground pass of a bordered label
    public static final int[] BORDER_FOREGROUND_OFFSET = { 1, 1 };
    /// Extra width and height of a bordered label
    public static final int BORDER_GROWTH = 2;

    private LabelImageComposer()
    {
    }

    /**
    @param bytesRef UTF-8 text (it ends at its first zero byte, if any)
    @return its code points; a lead byte takes the continuation bytes that
    follow it, up to the ones it announces (malformed sequences are not
    rejected)
    */
    /// BORROW: `bytesRef`: valid during the call.
    public static long[] decodeUtf8(byte[] bytesRef)
    {
        ArrayList<Long> codePoints = new ArrayList<Long>();
        int i = 0;

        while ( i < bytesRef.length && bytesRef[i] != 0 ) {
            long c = bytesRef[i] & 0xFF;
            int extra = 0;

            if ( (c & 0xE0) == 0xC0 ) {
                c &= 0x1F;
                extra = 1;
            }
            else if ( (c & 0xF0) == 0xE0 ) {
                c &= 0x0F;
                extra = 2;
            }
            else if ( (c & 0xF8) == 0xF0 ) {
                c &= 0x07;
                extra = 3;
            }
            i++;
            for ( ; extra > 0 && i < bytesRef.length &&
                    (bytesRef[i] & 0xC0) == 0x80; extra--, i++ ) {
                c = (c << 6) | (bytesRef[i] & 0x3F);
            }
            codePoints.add(c);
        }
        long[] result = new long[codePoints.size()];
        for ( int k = 0; k < result.length; k++ ) {
            result[k] = codePoints.get(k);
        }
        return result;
    }

    /**
    @param textWidth sum of the advances of the glyphs, in pixels
    @return width of the label: the text and the margins, at least 1
    */
    public static int calculateLabelWidth(int textWidth)
    {
        return Math.max(1, textWidth + 2 * MARGIN);
    }

    /**
    @param ascender pixels above the baseline
    @param descender pixels below the baseline
    @return height of the label: the line and the margins, at least 1
    */
    public static int calculateLabelHeight(int ascender, int descender)
    {
        return Math.max(1, ascender + descender + 2 * MARGIN);
    }

    /**
    Accumulates the coverage of a glyph: each covered pixel keeps the maximum
    of its coverage and the glyph's; the pixels out of the label are skipped.
    @param coverageRef coverage of the label (0 to 255), row by row from the top
    @param width width of the label
    @param height height of the label
    @param glyphRef coverage of the glyph (0 to 255), `pitch` values per row
    @param glyphWidth columns of the glyph
    @param glyphRows rows of the glyph
    @param pitch values per row of the glyph
    @param x0 column of the label where the glyph starts (pen position plus
    the left bearing of the glyph)
    @param y0 row of the label where the glyph starts (baseline minus the top
    bearing of the glyph)
    */
    /// BORROW: `coverageRef`, `glyphRef`: valid during the call.
    public static void addGlyphCoverage(int[] coverageRef, int width, int height,
        int[] glyphRef, int glyphWidth, int glyphRows, int pitch, int x0, int y0)
    {
        for ( int y = 0; y < glyphRows; y++ ) {
            int ty = y0 + y;
            if ( ty < 0 || ty >= height ) {
                continue;
            }
            for ( int x = 0; x < glyphWidth; x++ ) {
                int tx = x0 + x;
                if ( tx < 0 || tx >= width ) {
                    continue;
                }
                int a = glyphRef[y * pitch + x];
                int at = ty * width + tx;
                coverageRef[at] = Math.max(coverageRef[at], a);
            }
        }
    }

    /**
    @param coverageRef coverage of the label (0 to 255), row by row from the top
    @param width width of the label
    @param height height of the label
    @param color color of the text
    @return an image of the color (each channel truncated from c * 255), with
    the coverage as alpha, whose first row is the bottom row of the label
    */
    /// BORROW: `coverageRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static RGBAImageUncompressed composeCoverageImage(int[] coverageRef,
        int width, int height, ColorRgb color)
    {
        byte r = (byte)(int)(color.r() * 255.0);
        byte g = (byte)(int)(color.g() * 255.0);
        byte b = (byte)(int)(color.b() * 255.0);
        byte[] rgba = new byte[width * height * 4];

        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                int out = ((height - 1 - y) * width + x) * 4;
                rgba[out] = r;
                rgba[out + 1] = g;
                rgba[out + 2] = b;
                rgba[out + 3] = (byte)coverageRef[y * width + x];
            }
        }
        /// OWN: returned to the caller.
        RGBAImageUncompressed image = new RGBAImageUncompressed();
        image.setRawImage(width, height, rgba);
        return image;
    }
}
