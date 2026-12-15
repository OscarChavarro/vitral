package vsdk.toolkit.environment.geometry.doom;

/**
A record of the LINEDEFS lump of Doom, Heretic and Strife: a wall between
two vertices, with a side towards each sector it separates. The flags, the
special and the tag are kept as numbers; each game gives them a meaning. The
flags that the engine uses are those of DoomLineFlag.
*/
public class DoomLine
{
    private final int startVertex;
    private final int endVertex;
    private final int flags;
    private final int special;
    private final int tag;
    private final int frontSide;
    private final int backSide;

    public DoomLine()
    {
        this(0, 0, 0, 0, 0, DoomLineSideIndex.NO_SIDE.getIndex(), DoomLineSideIndex.NO_SIDE.getIndex());
    }

    public DoomLine(int inStartVertex, int inEndVertex, int inFlags, int inSpecial, int inTag, int inFrontSide,
                    int inBackSide)
    {
        startVertex = inStartVertex;
        endVertex = inEndVertex;
        flags = inFlags;
        special = inSpecial;
        tag = inTag;
        frontSide = inFrontSide;
        backSide = inBackSide;
    }

    /**
    Indices in DoomMap.getVertices()
    */
    public int getStartVertex()
    {
        return startVertex;
    }

    public int getEndVertex()
    {
        return endVertex;
    }

    public int getFlags()
    {
        return flags;
    }

    public boolean hasFlag(DoomLineFlag flag)
    {
        return flag.isIn(flags);
    }

    public int getSpecial()
    {
        return special;
    }

    public int getTag()
    {
        return tag;
    }

    /**
    Indices in DoomMap.getLineSides(), or DoomLineSideIndex.NO_SIDE
    */
    public int getFrontSide()
    {
        return frontSide;
    }

    public int getBackSide()
    {
        return backSide;
    }

    /**
    The front side (0) or the back side (1)
    */
    public int getSide(int side)
    {
        return side == 0 ? frontSide : backSide;
    }

    public boolean hasFrontSide()
    {
        return frontSide != DoomLineSideIndex.NO_SIDE.getIndex();
    }

    public boolean hasBackSide()
    {
        return backSide != DoomLineSideIndex.NO_SIDE.getIndex();
    }

    /**
    Whether it has its front side (0) or its back side (1)
    */
    public boolean hasSide(int side)
    {
        return side == 0 ? hasFrontSide() : hasBackSide();
    }
}
