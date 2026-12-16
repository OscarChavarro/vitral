package vsdk.toolkit.gui.viewer.doom;

/**
Sides of the lines of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and
the side the user selected in it, or all of them (DoomViewerElementPath).
*/
public class DoomViewerLineSideSelection
{
    private final String lump;
    private final int lineSide;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inLineSide the index of the selected side among the sides of the map, or -1 when all of them are selected
    */
    public DoomViewerLineSideSelection(String inLump, int inLineSide)
    {
        lump = inLump;
        lineSide = inLineSide;
    }

    public String getLump()
    {
        return lump;
    }

    public int getLineSide()
    {
        return lineSide;
    }
}
