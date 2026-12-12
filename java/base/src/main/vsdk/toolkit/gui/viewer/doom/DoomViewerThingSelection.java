package vsdk.toolkit.gui.viewer.doom;

/**
Things of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and the
thing the user selected in it, or all of them (DoomViewerElementPath).
*/
public class DoomViewerThingSelection
{
    private final String lump;
    private final int thing;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inThing the index of the selected thing among the things of the map, or -1 when all of them are selected
    */
    public DoomViewerThingSelection(String inLump, int inThing)
    {
        lump = inLump;
        thing = inThing;
    }

    public String getLump()
    {
        return lump;
    }

    public int getThing()
    {
        return thing;
    }
}
