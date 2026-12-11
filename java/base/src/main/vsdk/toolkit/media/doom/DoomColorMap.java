package vsdk.toolkit.media.doom;

/**
One light map of the Doom engine: the index of the palette that each of the 256 indexes of the palette becomes
under one level of light, or tinted (one of the maps of the COLORMAP lump).
*/
public class DoomColorMap
{
    private final byte[] indexes;

    /**
    indexes has DoomColorMaps.COLORS indexes (unsigned bytes)
    */
    public DoomColorMap(byte[] inIndexes)
    {
        indexes = inIndexes.clone();
    }

    /**
    The index of the palette that the map gives to the index color
    */
    public int getIndex(int color)
    {
        return indexes[color] & 0xFF;
    }
}
