package vsdk.toolkit.io.image.doom;

import java.io.IOException;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.media.doom.DoomColorMap;
import vsdk.toolkit.media.doom.DoomColorMaps;

/**
Reads the light maps of the Doom engine (the COLORMAP lump): whole maps of 256 indexes, one after the other. The
bytes after the last whole map (the COLORMAP of Doom has none) are not read into the maps.
*/
public final class DoomColorMapPersistence
{
    private static final String MAPS_TYPE = "vsdk.toolkit.media.doom.DoomColorMaps";
    private static final String MAP_TYPE = "vsdk.toolkit.media.doom.DoomColorMap";

    private DoomColorMapPersistence()
    {
    }

    /**
    The maps of the lump. Throws IOException when the lump can not be read or has no whole map.
    */
    public static DoomColorMaps importColorMaps(PersistenceElement in, int length) throws IOException
    {
        final int count = length / DoomColorMaps.COLORS;
        if ( count <= 0 ) {
            throw new IOException("DoomColorMapPersistence: no whole map");
        }
        DoomColorMaps maps = new DoomColorMaps();
        PersistenceLabel mapsLabel = in.startLabel(MAPS_TYPE, "colorMaps");
        try {
            for ( int k = 0; k < count; k++ ) {
                maps.add(importColorMap(in));
            }
        }
        finally {
            in.endLabel(mapsLabel);
        }
        return maps;
    }

    /**
    One map
    */
    private static DoomColorMap importColorMap(PersistenceElement in) throws IOException
    {
        byte[] indexes = new byte[DoomColorMaps.COLORS];
        PersistenceLabel label = in.startLabel(MAP_TYPE, "colorMap");
        try {
            in.readBytes(indexes, 0, indexes.length);
        }
        catch ( IOException e ) {
            throw new IOException("DoomColorMapPersistence: can not read the lump", e);
        }
        finally {
            in.endLabel(label);
        }
        return new DoomColorMap(indexes);
    }
}
