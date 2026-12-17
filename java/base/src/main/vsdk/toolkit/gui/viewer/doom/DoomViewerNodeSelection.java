package vsdk.toolkit.gui.viewer.doom;

/**
Nodes of the BSP of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and
the node the user selected in it, or all of them (DoomViewerElementPath).
*/
public class DoomViewerNodeSelection
{
    private final String lump;
    private final int node;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inNode the index of the selected node among the nodes of the BSP of the map, or -1 when all of them are
    selected
    */
    public DoomViewerNodeSelection(String inLump, int inNode)
    {
        lump = inLump;
        node = inNode;
    }

    public String getLump()
    {
        return lump;
    }

    public int getNode()
    {
        return node;
    }
}
