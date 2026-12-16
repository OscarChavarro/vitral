package vsdk.toolkit.gui.viewer.doom;

/**
Sectors of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and
the sector the user selected in it, or all of them (DoomViewerElementPath).
*/
public class DoomViewerSectorSelection
{
    private final String lump;
    private final int sector;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inSector the index of the selected sector among the sectors of the map, or -1 when all of them are selected
    */
    public DoomViewerSectorSelection(String inLump, int inSector)
    {
        lump = inLump;
        sector = inSector;
    }

    public String getLump()
    {
        return lump;
    }

    public int getSector()
    {
        return sector;
    }
}
