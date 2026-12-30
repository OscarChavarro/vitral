package vsdk.toolkit.physics.doom;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.environment.geometry.doom.DoomDirectedLine;

/**
A line of a map as the physics of the Doom engine sees it, in fixed point:
its line, its box, its direction (DoomPlanarGeometry.slopeOf), its flags
(DoomLine) and the sectors in front of it and behind it
*/
public class DoomWall
{
    public static final int NO_SECTOR = -1;

    private final DoomDirectedLine line;
    private final Bounds2Di box;
    private final int slope;
    private final int flags;
    private final int frontSector;
    private final int backSector;

    public DoomWall()
    {
        this(new DoomDirectedLine(0, 0, 0, 0), new Bounds2Di(), 0, 0, NO_SECTOR, NO_SECTOR);
    }

    public DoomWall(DoomDirectedLine inLine, Bounds2Di inBox, int inSlope, int inFlags, int inFrontSector,
                    int inBackSector)
    {
        line = inLine;
        box = inBox;
        slope = inSlope;
        flags = inFlags;
        frontSector = inFrontSector;
        backSector = inBackSector;
    }

    public DoomDirectedLine getLine()
    {
        return line;
    }

    public Bounds2Di getBox()
    {
        return box;
    }

    public int getSlope()
    {
        return slope;
    }

    public int getFlags()
    {
        return flags;
    }

    public int getFrontSector()
    {
        return frontSector;
    }

    /**
    NO_SECTOR for a one sided line
    */
    public int getBackSector()
    {
        return backSector;
    }
}
