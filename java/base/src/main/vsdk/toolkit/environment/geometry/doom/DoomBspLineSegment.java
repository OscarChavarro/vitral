package vsdk.toolkit.environment.geometry.doom;

/**
A record of the SEGS lump: the part of a line that bounds a leaf of
the BSP. The angle is the binary angle of the direction from the start to
the end vertex, in the 16 bits of the lump (0x4000 is 90 degrees); the
offset is the distance, in map units, from the start of the side of the
line to the start of the line segment.
*/
public class DoomBspLineSegment
{
    private final int startVertex;
    private final int endVertex;
    private final int angle;
    private final int line;
    private final int side;
    private final int offset;

    public DoomBspLineSegment()
    {
        this(0, 0, 0, 0, 0, 0);
    }

    public DoomBspLineSegment(int inStartVertex, int inEndVertex, int inAngle, int inLine, int inSide,
                              int inOffset)
    {
        startVertex = inStartVertex;
        endVertex = inEndVertex;
        angle = inAngle;
        line = inLine;
        side = inSide;
        offset = inOffset;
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

    public int getAngle()
    {
        return angle;
    }

    /**
    Index in DoomMap.getLines()
    */
    public int getLine()
    {
        return line;
    }

    /**
    0 when the seg runs along the front side of its line, 1 along the back side
    */
    public int getSide()
    {
        return side;
    }

    public int getOffset()
    {
        return offset;
    }
}
