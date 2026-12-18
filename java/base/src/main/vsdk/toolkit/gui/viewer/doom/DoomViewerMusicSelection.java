package vsdk.toolkit.gui.viewer.doom;

/**
A music selected in a viewer of the WAD files of the Doom engine, and maybe one of its events (DoomViewerElementPath).
*/
public class DoomViewerMusicSelection
{
    private final String path;
    private final String lump;
    private final int event;

    /**
    @param inPath the element path of the lump, with its index when two lumps of the folder have the same name
    @param inLump the name of the lump, such as "D_E1M1"
    @param inEvent the index of the selected event among the events of the lump, or -1 when none is selected
    */
    public DoomViewerMusicSelection(String inPath, String inLump, int inEvent)
    {
        path = inPath;
        lump = inLump;
        event = inEvent;
    }

    public String getPath()
    {
        return path;
    }

    public String getLump()
    {
        return lump;
    }

    public int getEvent()
    {
        return event;
    }
}
