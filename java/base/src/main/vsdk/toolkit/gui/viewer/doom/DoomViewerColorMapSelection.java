package vsdk.toolkit.gui.viewer.doom;

/**
A light map of a lump of light maps (COLORMAP), as `DoomViewerElementPath`
gives it.
*/
public final class DoomViewerColorMapSelection
{
    private final String lump;
    private final int map;

    /**
    @param lump the name of the lump, such as `"COLORMAP"`
    @param map the index of the map in the lump
    */
    public DoomViewerColorMapSelection(String lump, int map)
    {
        this.lump = lump;
        this.map = map;
    }

    public String getLump()
    {
        return lump;
    }

    public int getMap()
    {
        return map;
    }

    /** @return the name of the map, such as `"colorMap[0]"` */
    public String getMapName()
    {
        return "colorMap[" + map + "]";
    }
}
