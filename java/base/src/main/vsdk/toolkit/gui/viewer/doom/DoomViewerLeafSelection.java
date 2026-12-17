package vsdk.toolkit.gui.viewer.doom;

/**
Leaves of the BSP of a map (its sub sectors) selected in a viewer of the WAD files of the Doom engine: the name of the
lump of the map and the leaf the user selected in it, or all of them (DoomViewerElementPath).
*/
public class DoomViewerLeafSelection
{
    private final String lump;
    private final int leaf;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inLeaf the index of the selected leaf among the leaves of the BSP of the map (DoomMap.getLeaves), or -1 when
    all of them are selected
    */
    public DoomViewerLeafSelection(String inLump, int inLeaf)
    {
        lump = inLump;
        leaf = inLeaf;
    }

    public String getLump()
    {
        return lump;
    }

    public int getLeaf()
    {
        return leaf;
    }
}
