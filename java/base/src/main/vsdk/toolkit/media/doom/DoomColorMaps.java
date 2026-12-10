package vsdk.toolkit.media.doom;

import java.util.ArrayList;

/**
The light maps of the Doom engine (the COLORMAP lump): each one maps the 256 indexes of the palette to the indexes
of the same colors under less light, or tinted. Doom has 34: from full light (0) to darkness (31), the one of the
invulnerability (32) and a black one (33).
*/
public class DoomColorMaps
{
    /// The colors that each map maps
    public static final int COLORS = 256;

    private final ArrayList<Integer> indexes;

    /**
    indexes has whole maps of COLORS indexes (unsigned bytes), one after the other
    */
    public DoomColorMaps(ArrayList<Integer> inIndexes)
    {
        indexes = new ArrayList<Integer>(inIndexes);
    }

    /**
    The number of maps
    */
    public int getCount()
    {
        return indexes.size() / COLORS;
    }

    /**
    The index of the palette that the map gives to the index color
    */
    public int getIndex(int map, int color)
    {
        return indexes.get(map * COLORS + color);
    }
}
