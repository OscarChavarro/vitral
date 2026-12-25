package vsdk.toolkit.render.raster;

import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.font.VgaFont;

/**
A dump of the memory of the text mode of the VGA in its mode of 80 x 25
characters (at 0xB800:0000 on the PC): two bytes for each cell, row by row,
the character, in the code page of the screen, and its attribute, with the
color of the character in the low 4 bits, the color of the background in the
next 3 and the blink in the high one. Screens such as the ENDOOM lump of the
Doom engine are such dumps.

Its image is the one the VGA shows with a font of 8 pixels wide: each cell
is the glyph of its character, with its pixels in the color of the character
and the others in the color of the background, from the 16 colors of the
text mode. The image is meant to be shown scaled by a whole factor
(getScale) and with the nearest pixel, so that each of its pixels is a
square of the same size.
*/
public class VgaTextScreenDump
{
    public static final int COLUMNS = 80;
    public static final int ROWS = 25;
    public static final int SIZE = 2 * COLUMNS * ROWS;

    // The 16 colors of the text mode of the VGA (those of the CGA), 0xRRGGBB
    private static final int[] COLORS = {
        0x000000, 0x0000AA, 0x00AA00, 0x00AAAA, 0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA,
        0x555555, 0x5555FF, 0x55FF55, 0x55FFFF, 0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF
    };

    private final byte[] bytes;

    /**
    bytes has the SIZE bytes of the dump
    */
    public VgaTextScreenDump(byte[] inBytes)
    {
        if ( inBytes.length != SIZE ) {
            throw new IllegalArgumentException("VgaTextScreenDump: " + inBytes.length +
                " bytes are not a screen of " + SIZE);
        }
        bytes = inBytes.clone();
    }

    /**
    The color index (0 to 15) of the palette of the text mode, as 0xRRGGBB
    */
    public static int getColor(int index)
    {
        return COLORS[index];
    }

    public int getCharacter(int column, int row)
    {
        return bytes[2 * (row * COLUMNS + column)] & 0xFF;
    }

    public int getAttribute(int column, int row)
    {
        return bytes[2 * (row * COLUMNS + column) + 1] & 0xFF;
    }

    /**
    The color of the character, from 0 to 15
    */
    public int getForeground(int column, int row)
    {
        return getAttribute(column, row) & 0x0F;
    }

    /**
    The color of the background, from 0 to 7
    */
    public int getBackground(int column, int row)
    {
        return (getAttribute(column, row) >> 4) & 0x07;
    }

    public boolean isBlinking(int column, int row)
    {
        return (getAttribute(column, row) & 0x80) != 0;
    }

    /**
    The width of the image of the screen, in pixels
    */
    public static int getImageWidth(VgaFont font)
    {
        return COLUMNS * VgaFont.GLYPH_WIDTH;
    }

    /**
    The height of the image of the screen, in pixels
    */
    public static int getImageHeight(VgaFont font)
    {
        return ROWS * font.getGlyphHeight();
    }

    /**
    The image of the screen, its first row the top one
    @param font the font of the characters
    @param blinkingShown false for the half of the blink in which the
    characters that blink are not shown, only their background
    @return a new image of getImageWidth(font) x getImageHeight(font) pixels
    */
    /// OWN (return): new object; the caller holds it.
    public RGBImageUncompressed computeImage(VgaFont font, boolean blinkingShown)
    {
        final int glyphHeight = font.getGlyphHeight();
        /// OWN: returned to the caller.
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(getImageWidth(font), getImageHeight(font));
        for ( int row = 0; row < ROWS; row++ ) {
            for ( int column = 0; column < COLUMNS; column++ ) {
                final int character = getCharacter(column, row);
                final int foreground = COLORS[getForeground(column, row)];
                final int background = COLORS[getBackground(column, row)];
                final boolean shown = blinkingShown || !isBlinking(column, row);
                for ( int y = 0; y < glyphHeight; y++ ) {
                    for ( int x = 0; x < VgaFont.GLYPH_WIDTH; x++ ) {
                        final int color = shown && font.isSet(character, x, y) ? foreground : background;
                        image.putPixel(column * VgaFont.GLYPH_WIDTH + x, row * glyphHeight + y,
                            (byte)(color >> 16), (byte)(color >> 8), (byte)color);
                    }
                }
            }
        }
        return image;
    }

    /**
    The largest whole factor by which an image fits in a viewport, and 1 when
    not even the image fits
    */
    public static int getScale(int imageWidth, int imageHeight, int viewportWidth, int viewportHeight)
    {
        return Math.max(1, Math.min(viewportWidth / imageWidth, viewportHeight / imageHeight));
    }

    /**
    The first pixel, along one axis of the viewport, of an image of imageSize
    pixels scaled by scale and centered in viewportSize pixels (negative when
    the image does not fit)
    */
    public static int getOffset(int imageSize, int scale, int viewportSize)
    {
        return Math.floorDiv(viewportSize - imageSize * scale, 2);
    }
}
