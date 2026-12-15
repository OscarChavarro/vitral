package vsdk.toolkit.gui.viewer.doom;

/**
Vertices of a map selected in a viewer of the WAD files of the Doom engine: the name of the lump of the map and the
vertex the user selected in it, or all of them (DoomViewerElementPath).
*/
public class DoomViewerVertexSelection
{
    private final String lump;
    private final int vertex;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inVertex the index of the selected vertex among the vertices of the map, or -1 when all of them are selected
    */
    public DoomViewerVertexSelection(String inLump, int inVertex)
    {
        lump = inLump;
        vertex = inVertex;
    }

    public String getLump()
    {
        return lump;
    }

    public int getVertex()
    {
        return vertex;
    }
}
