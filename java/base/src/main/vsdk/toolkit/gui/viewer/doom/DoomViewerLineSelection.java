package vsdk.toolkit.gui.viewer.doom;

/**
Lines of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and the
line the user selected in it, or all of them (DoomViewerElementPath).
*/
public class DoomViewerLineSelection
{
    private final String lump;
    private final int line;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inLine the index of the selected line among the lines of the map, or -1 when all of them are selected
    */
    public DoomViewerLineSelection(String inLump, int inLine)
    {
        lump = inLump;
        line = inLine;
    }

    public String getLump()
    {
        return lump;
    }

    public int getLine()
    {
        return line;
    }
}
