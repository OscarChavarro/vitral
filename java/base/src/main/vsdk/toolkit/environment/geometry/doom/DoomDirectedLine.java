package vsdk.toolkit.environment.geometry.doom;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

/**
A line of the map plane in fixed point, given by one of its points and its
direction: a trace, a partition or the line of a wall
*/
public class DoomDirectedLine
{
    private final Vector2Di origin;
    private final Vector2Di direction;

    public DoomDirectedLine(int inX, int inY, int inDirectionX, int inDirectionY)
    {
        origin = new Vector2Di(inX, inY);
        direction = new Vector2Di(inDirectionX, inDirectionY);
    }

    public int getX()
    {
        return origin.x();
    }

    public int getY()
    {
        return origin.y();
    }

    public int getDirectionX()
    {
        return direction.x();
    }

    public int getDirectionY()
    {
        return direction.y();
    }
}
