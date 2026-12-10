package vsdk.toolkit.physics.doom;

/**
A body that moves on a map of the Doom engine, as the object of the player:
its position, its momentum, the angle it faces, its size and the floor and
the ceiling that it found at its position.  All of it is in the fixed point
of the engine, in map units. The angle is an unsigned binary angle kept in
an `int` (LookUpTableTrigonometricDefs).
*/
public class DoomBody
{
    private int x;
    private int y;
    private int z;
    private int momentumX;
    private int momentumY;
    private int momentumZ;
    private int angle;
    private final int radius;
    private final int height;
    private int floorZ;
    private int ceilingZ;

    /**
    A body at rest standing on the floor
    */
    public DoomBody(int inX, int inY, int inAngle, int inRadius, int inHeight, int inFloorZ, int inCeilingZ)
    {
        x = inX;
        y = inY;
        z = inFloorZ;
        momentumX = 0;
        momentumY = 0;
        momentumZ = 0;
        angle = inAngle;
        radius = inRadius;
        height = inHeight;
        floorZ = inFloorZ;
        ceilingZ = inCeilingZ;
    }

    /**
    A copy of a body, as the C++ port copies it by value
    */
    public DoomBody(DoomBody other)
    {
        x = other.x;
        y = other.y;
        z = other.z;
        momentumX = other.momentumX;
        momentumY = other.momentumY;
        momentumZ = other.momentumZ;
        angle = other.angle;
        radius = other.radius;
        height = other.height;
        floorZ = other.floorZ;
        ceilingZ = other.ceilingZ;
    }

    public int getX()
    {
        return x;
    }

    public int getY()
    {
        return y;
    }

    public int getZ()
    {
        return z;
    }

    public int getMomentumX()
    {
        return momentumX;
    }

    public int getMomentumY()
    {
        return momentumY;
    }

    public int getMomentumZ()
    {
        return momentumZ;
    }

    public int getAngle()
    {
        return angle;
    }

    public int getRadius()
    {
        return radius;
    }

    public int getHeight()
    {
        return height;
    }

    public int getFloorZ()
    {
        return floorZ;
    }

    public int getCeilingZ()
    {
        return ceilingZ;
    }

    /**
    Puts the body at a new position of the plane, with the floor and the
    ceiling found there
    */
    public void moveTo(int inX, int inY, int inFloorZ, int inCeilingZ)
    {
        x = inX;
        y = inY;
        floorZ = inFloorZ;
        ceilingZ = inCeilingZ;
    }

    public void setZ(int inZ)
    {
        z = inZ;
    }

    public void setMomentum(int inX, int inY)
    {
        momentumX = inX;
        momentumY = inY;
    }

    public void setMomentumZ(int inZ)
    {
        momentumZ = inZ;
    }

    public void setAngle(int inAngle)
    {
        angle = inAngle;
    }
}
