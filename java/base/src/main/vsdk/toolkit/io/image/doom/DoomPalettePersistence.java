package vsdk.toolkit.io.image.doom;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.media.palette.RGBColorPalette;

/**
Reads the palettes of the Doom engine (PLAYPAL): palettes of 256 colors of 3
bytes (red, green, blue), one after the other. Doom has 14: the normal one,
and the tints of damage, of the items picked up and of the radiation suit.
*/
public final class DoomPalettePersistence
{
    public static final int COLORS = 256;
    public static final int PALETTE_SIZE = 3 * COLORS;

    private static final String PALETTES_TYPE = "vsdk.toolkit.media.palette.RGBColorPalette[]";
    private static final String PALETTE_TYPE = "vsdk.toolkit.media.palette.RGBColorPalette";
    private static final String COLOR_TYPE = "vsdk.toolkit.media.image.RGBPixel";

    private DoomPalettePersistence()
    {
    }

    /**
    The first palette; throws IOException for a lump shorter than a palette
    */
    public static RGBColorPalette importPalette(PersistenceElement in, int length) throws IOException
    {
        if ( length < PALETTE_SIZE ) {
            throw new IOException("DoomPalettePersistence: the lump is shorter than a palette");
        }
        // A new palette has 256 gray levels
        RGBColorPalette palette = new RGBColorPalette();
        palette.init(COLORS);
        PersistenceLabel label = in.startLabel(PALETTE_TYPE, "palette");
        try {
            for ( int i = 0; i < COLORS; i++ ) {
                PersistenceLabel colorLabel = in.startLabel(COLOR_TYPE, "color");
                final int red = in.readUInt8();
                final int green = in.readUInt8();
                final int blue = in.readUInt8();
                in.endLabel(colorLabel);
                palette.setColorAt(i, red / 255.0, green / 255.0, blue / 255.0);
            }
        }
        catch ( IOException e ) {
            throw new IOException("DoomPalettePersistence: can not read the lump", e);
        }
        finally {
            in.endLabel(label);
        }
        return palette;
    }

    /**
    All the whole palettes of the lump; throws IOException for a lump shorter than a palette
    */
    public static ArrayList<RGBColorPalette> importPalettes(PersistenceElement in, int length) throws IOException
    {
        final int count = length / PALETTE_SIZE;
        if ( count <= 0 ) {
            throw new IOException("DoomPalettePersistence: the lump is shorter than a palette");
        }
        ArrayList<RGBColorPalette> palettes = new ArrayList<RGBColorPalette>();
        PersistenceLabel label = in.startLabel(PALETTES_TYPE, "palettes");
        try {
            for ( int k = 0; k < count; k++ ) {
                palettes.add(importPalette(in, PALETTE_SIZE));
            }
        }
        finally {
            in.endLabel(label);
        }
        return palettes;
    }
}
