package vsdk.toolkit.environment.geometry.doom;

/**
The values of the side of a line (DoomLine.getFrontSide, DoomLine.getBackSide) that are not an index in
DoomMap.getLineSides().
*/
public enum DoomLineSideIndex
{
    /** The line has not that side */
    NO_SIDE(-1);

    private final int index;

    DoomLineSideIndex(int inIndex)
    {
        index = inIndex;
    }

    /**
    The value in a record of the LINEDEFS lump
    */
    public int getIndex()
    {
        return index;
    }
}
