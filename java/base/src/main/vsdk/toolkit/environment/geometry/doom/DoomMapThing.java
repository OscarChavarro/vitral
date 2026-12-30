package vsdk.toolkit.environment.geometry.doom;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

/**
A thing of a map of the Doom engine (a record of the THINGS lump): where it
starts, the angle it faces (degrees counterclockwise from +x, multiple of
45), its type (DoomEdNum) and its flags (the skills and the game modes it
appears in). The type is kept as it was read, so that a type no game knows is written back as it was;
getThingType names it (DoomMapThingType)
*/
public class DoomMapThing
{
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

    /**
    The type of the thing among the types of DOOM and DOOM II, or DoomMapThingType.UNKNOWN
    */
    public DoomMapThingType getThingType()
    {
        return DoomMapThingType.of(type);
    }

    public int getFlags()
    {
        return flags;
    }
}
