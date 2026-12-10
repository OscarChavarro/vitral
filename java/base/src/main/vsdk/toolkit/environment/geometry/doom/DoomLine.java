package vsdk.toolkit.environment.geometry.doom;

/**
A record of the LINEDEFS lump of Doom, Heretic and Strife: a wall between
two vertices, with a side towards each sector it separates. The flags, the
special and the tag are kept as numbers; each game gives them a meaning.
*/
public class DoomLine
{
    // The side number of a line without that side
    public static final int NO_SIDE = -1;
    // Flags of a line: it blocks the moves, it blocks the moves of the
    // monsters, it has two sides, its upper texture hangs from the ceiling of
    // its front sector, its lower texture (or its middle texture) is placed
    // from the bottom, and the automap shows it as a wall of one side (the
    // secret doors, ML_SECRET)
    public static final int BLOCKS = 1;
    public static final int BLOCKS_MONSTERS = 2;
    public static final int TWO_SIDED = 4;
    public static final int UPPER_TEXTURE_UNPEGGED = 8;
    public static final int LOWER_TEXTURE_UNPEGGED = 16;
    public static final int SECRET = 32;

    private final int startVertex;
    private final int endVertex;
    private final int flags;
    private final int special;
    private final int tag;
    private final int frontSide;
    private final int backSide;

    public DoomLine()
    {
        this(0, 0, 0, 0, 0, NO_SIDE, NO_SIDE);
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

    public int getSpecial()
    {
        return special;
    }

    public int getTag()
    {
        return tag;
    }

    /**
    Indices in DoomMap.getLineSides(), or NO_SIDE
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
}
