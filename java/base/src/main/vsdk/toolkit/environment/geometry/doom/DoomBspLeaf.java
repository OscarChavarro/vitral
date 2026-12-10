package vsdk.toolkit.environment.geometry.doom;

/**
A record of the SSECTORS lump: a convex leaf of the BSP, bounded by
consecutive line segments of the SEGS lump.
*/
public class DoomBspLeaf
{
    private final int lineSegmentCount;
    private final int firstLineSegment;

    public DoomBspLeaf()
    {
        this(0, 0);
    }

    public DoomBspLeaf(int inLineSegmentCount, int inFirstLineSegment)
    {
        lineSegmentCount = inLineSegmentCount;
        firstLineSegment = inFirstLineSegment;
    }

    public int getLineSegmentCount()
    {
        return lineSegmentCount;
    }

    /**
    Index in DoomMap.getLineSegments()
    */
    public int getFirstLineSegment()
    {
        return firstLineSegment;
    }
}
