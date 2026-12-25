package vsdk.toolkit.media.doom;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.media.image.RGBImageUncompressed;

/**
An image of the Doom engine: a patch, a flat, a sprite or a texture made of
patches. Each texel is an index in the palette, or is transparent. The
offsets place a patch or a sprite from its origin (the engine draws a patch
at x - leftOffset, y - topOffset); they are 0 for flats and textures.

Rows go from the top: the texel (x, y) is at y * width + x. The indexes are
unsigned bytes, from 0 to 255.
*/
public class DoomPicture
{
    private final int width;
    private final int height;
    private final int leftOffset;
    private final int topOffset;
    private final ArrayList<Integer> indexes;
    // 1 for an opaque texel, 0 for a transparent one
    private final ArrayList<Integer> opaque;

    /**
    An empty picture, of 0 x 0 texels
    */
    public DoomPicture()
    {
        this(0, 0, 0, 0, new ArrayList<Integer>(), new ArrayList<Integer>());
    }

    /**
    indexes and opaque have width * height values
    */
    public DoomPicture(int inWidth, int inHeight, int inLeftOffset, int inTopOffset, ArrayList<Integer> inIndexes,
                       ArrayList<Integer> inOpaque)
    {
        width = inWidth;
        height = inHeight;
        leftOffset = inLeftOffset;
        topOffset = inTopOffset;
        indexes = new ArrayList<Integer>(inIndexes);
        opaque = new ArrayList<Integer>(inOpaque);
    }

    public int getWidth()
    {
        return width;
    }

    public int getHeight()
    {
        return height;
    }

    public int getLeftOffset()
    {
        return leftOffset;
    }

    public int getTopOffset()
    {
        return topOffset;
    }

    public boolean isEmpty()
    {
        return width == 0 || height == 0;
    }

    public int getIndex(int x, int y)
    {
        return indexes.get(y * width + x);
    }

    public boolean isOpaque(int x, int y)
    {
        return opaque.get(y * width + x) != 0;
    }

    /**
    Whether some texel is transparent
    */
    public boolean hasTransparency()
    {
        for ( int i = 0; i < opaque.size(); i++ ) {
            if ( opaque.get(i) == 0 ) {
                return true;
            }
        }
        return false;
    }

    /**
    The bytes of each color of the palette, 256 * 3
    */
    /// BORROW: `rgbRef`: valid during the call.
    private static void paletteBytes(RGBColorPalette palette, byte[] rgbRef)
    {
        for ( int i = 0; i < palette.size() && i < 256; i++ ) {
            /// OWN: used only in this method; released at its end.
            final ColorRgb color = palette.getColorAt(i);
            if ( color != null ) {
                rgbRef[i * 3] = (byte)(int)(color.r() * 255.0 + 0.5);
                rgbRef[i * 3 + 1] = (byte)(int)(color.g() * 255.0 + 0.5);
                rgbRef[i * 3 + 2] = (byte)(int)(color.b() * 255.0 + 0.5);
            }
        }
    }

    /**
    The colors of the texels in the palette, black where they are transparent
    */
    /// OWN (return): new object; the caller holds it.
    public RGBImageUncompressed exportToRgbImage(RGBColorPalette palette)
    {
        byte[] rgb = new byte[256 * 3];
        paletteBytes(palette, rgb);
        /// OWN: returned to the caller.
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(width, height);
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                final int i = isOpaque(x, y) ? getIndex(x, y) * 3 : -1;
                if ( i < 0 ) {
                    image.putPixel(x, y, (byte)0, (byte)0, (byte)0);
                    continue;
                }
                image.putPixel(x, y, rgb[i], rgb[i + 1], rgb[i + 2]);
            }
        }
        return image;
    }

    /**
    The colors of the texels in the palette, with an alpha of 0 where they are transparent and of 255 elsewhere
    */
    /// OWN (return): new object; the caller holds it.
    public RGBAImageUncompressed exportToRgbaImage(RGBColorPalette palette)
    {
        byte[] rgb = new byte[256 * 3];
        paletteBytes(palette, rgb);
        /// OWN: returned to the caller.
        RGBAImageUncompressed image = new RGBAImageUncompressed();
        image.init(width, height);
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                if ( !isOpaque(x, y) ) {
                    image.putPixel(x, y, (byte)0, (byte)0, (byte)0, (byte)0);
                    continue;
                }
                final int i = getIndex(x, y) * 3;
                image.putPixel(x, y, rgb[i], rgb[i + 1], rgb[i + 2], (byte)255);
            }
        }
        return image;
    }
}
