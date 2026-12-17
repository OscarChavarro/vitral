package vsdk.toolkit.gui.viewer.doom;

/**
Line segments of the BSP of a map (its segs) selected in a viewer of the WAD files of the Doom engine: the name of the
lump of the map and the line segment the user selected in it, or all of them (DoomViewerElementPath).
*/
public class DoomViewerLineSegmentSelection
{
    private final String lump;
    private final int lineSegment;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inLineSegment the index of the selected line segment among the line segments of the BSP of the map
    (DoomMap.getLineSegments), or -1 when all of them are selected
    */
    public DoomViewerLineSegmentSelection(String inLump, int inLineSegment)
    {
        lump = inLump;
        lineSegment = inLineSegment;
    }

    public String getLump()
    {
        return lump;
    }

    public int getLineSegment()
    {
        return lineSegment;
    }
}
