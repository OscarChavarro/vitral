package vsdk.toolkit.io.image.doom;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.media.doom.DoomColorMaps;

/**
Reads the light maps of the Doom engine (the COLORMAP lump): whole maps of 256 indexes, one after the other. The
bytes after the last whole map (the COLORMAP of Doom has none) are not read into the maps.
*/
public final class DoomColorMapPersistence
{
    private DoomColorMapPersistence()
    {
    }

    /**
    The maps of the lump. Throws IOException when the lump can not be read or has no whole map.
    */
    public static DoomColorMaps importColorMaps(PersistenceElement in, int length) throws IOException
    {
        final DoomLumpBytes lump = new DoomLumpBytes(in, length, "DoomColorMapPersistence",
            "vsdk.toolkit.media.doom.DoomColorMaps", "colormap");
        final int size = lump.size() / DoomColorMaps.COLORS * DoomColorMaps.COLORS;
        if ( size == 0 ) {
            lump.fail("no whole map");
        }
        ArrayList<Integer> indexes = new ArrayList<Integer>();
        for ( int i = 0; i < size; i++ ) {
            indexes.add(lump.readUnsignedByte(i));
        }
        return new DoomColorMaps(indexes);
    }
}
