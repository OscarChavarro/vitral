package vsdk.toolkit.physics.doom;

/**
What a body finds at a position of a map (P_CheckPosition): whether no
wall stops it there, the highest floor and the lowest ceiling of the
sectors that it touches, and the lowest floor (where it could fall down)
*/
public class DoomPlacement
{
    private final boolean free;
    private final int floorZ;
    private final int ceilingZ;
    private final int dropOffZ;

    public DoomPlacement(boolean inFree, int inFloorZ, int inCeilingZ, int inDropOffZ)
    {
        free = inFree;
        floorZ = inFloorZ;
        ceilingZ = inCeilingZ;
        dropOffZ = inDropOffZ;
    }

    /**
    False when a one sided line or a line that blocks crosses the body
    */
    public boolean isFree()
    {
        return free;
    }

    public int getFloorZ()
    {
        return floorZ;
    }

    public int getCeilingZ()
    {
        return ceilingZ;
    }

    public int getDropOffZ()
    {
        return dropOffZ;
    }
}
