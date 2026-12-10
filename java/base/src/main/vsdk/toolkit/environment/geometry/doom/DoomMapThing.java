package vsdk.toolkit.environment.geometry.doom;

import vsdk.toolkit.common.linealAlgebra.Vector2Di;

/**
A thing of a map of the Doom engine (a record of the THINGS lump): where it
starts, the angle it faces (degrees counterclockwise from +x, multiple of
45), its type (DoomEdNum) and its flags (the skills and the game modes it
appears in)
*/
public class DoomMapThing
{
    // The type of the start of the first player
    public static final int PLAYER_1_START = 1;
    // Where the teleports of the sector of the thing take the player
    public static final int TELEPORT_DESTINATION = 14;

    private final Vector2Di position;
    private final int angle;
    private final int type;
    private final int flags;

    public DoomMapThing()
    {
        this(new Vector2Di(), 0, 0, 0);
    }

    public DoomMapThing(Vector2Di inPosition, int inAngle, int inType, int inFlags)
    {
        position = inPosition;
        angle = inAngle;
        type = inType;
        flags = inFlags;
    }

    public Vector2Di getPosition()
    {
        return position;
    }

    public int getAngle()
    {
        return angle;
    }

    public int getType()
    {
        return type;
    }

    public int getFlags()
    {
        return flags;
    }
}
