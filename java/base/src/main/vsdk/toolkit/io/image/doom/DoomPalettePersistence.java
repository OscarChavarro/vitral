package vsdk.toolkit.io.image.doom;

import java.io.IOException;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.media.RGBColorPalette;

/**
Reads the palette of the Doom engine: the first of the palettes of PLAYPAL,
256 colors of 3 bytes (red, green, blue)
*/
public final class DoomPalettePersistence
{
    public static final int COLORS = 256;
    public static final int PALETTE_SIZE = 3 * COLORS;

    private DoomPalettePersistence()
    {
    }

    /**
    The palette; throws IOException for a lump shorter than a palette
    */
    public static RGBColorPalette importPalette(PersistenceElement in, int length) throws IOException
    {
        final DoomLumpBytes lump = new DoomLumpBytes(in, length < PALETTE_SIZE ? length : PALETTE_SIZE,
            "DoomPalettePersistence", "vsdk.toolkit.media.RGBColorPalette", "palette");
        if ( lump.size() < PALETTE_SIZE ) {
            lump.fail("the lump is shorter than a palette");
        }
        // A new palette has 256 gray levels
        RGBColorPalette palette = new RGBColorPalette();
        palette.init(COLORS);
        for ( int i = 0; i < COLORS; i++ ) {
            palette.setColorAt(i, lump.readUnsignedByte(3 * i) / 255.0, lump.readUnsignedByte(3 * i + 1) / 255.0,
                lump.readUnsignedByte(3 * i + 2) / 255.0);
        }
        return palette;
    }
}
