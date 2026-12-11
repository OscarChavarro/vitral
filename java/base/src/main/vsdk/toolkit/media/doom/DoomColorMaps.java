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

    private final ArrayList<DoomColorMap> maps;

    /**
    No maps: they are given with add
    */
    public DoomColorMaps()
    {
        maps = new ArrayList<DoomColorMap>();
    }

    /**
    indexes has whole maps of COLORS indexes (unsigned bytes), one after the other
    */
    public DoomColorMaps(ArrayList<Integer> inIndexes)
    {
        this();
        byte[] map = new byte[COLORS];
        for ( int i = 0; i + COLORS <= inIndexes.size(); i += COLORS ) {
            for ( int color = 0; color < COLORS; color++ ) {
                map[color] = (byte)(int)inIndexes.get(i + color);
            }
            maps.add(new DoomColorMap(map));
        }
    }

    /**
    Adds a map after the others
    */
    public void add(DoomColorMap map)
    {
        maps.add(map);
    }

    /**
    The number of maps
    */
    public int getCount()
    {
        return maps.size();
    }

    /**
    The map of a level of light
    */
    public DoomColorMap getMap(int map)
    {
        return maps.get(map);
    }

    /**
    The index of the palette that the map gives to the index color
    */
    public int getIndex(int map, int color)
    {
        return maps.get(map).getIndex(color);
    }
}
