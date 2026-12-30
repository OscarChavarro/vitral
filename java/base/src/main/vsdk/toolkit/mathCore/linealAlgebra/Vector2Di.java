package vsdk.toolkit.mathCore.linealAlgebra;

/**
A point or a direction in the plane with integer coordinates.

The class does not know the unit of its coordinates: they can be the units
of a grid, the units of a map or fixed point numbers. The operations only
add, subtract and scale by an integer, in `int` arithmetic, so they give the
same result whatever the unit is.
*/
public final class Vector2Di
{
    private final int x;
    private final int y;

    public Vector2Di()
    {
        this(0, 0);
    }

    public Vector2Di(int x, int y)
    {
        this.x = x;
        this.y = y;
    }

    public int x()
    {
        return x;
    }

    public int y()
    {
        return y;
    }

    public Vector2Di withX(int nx)
    {
        return new Vector2Di(nx, y);
    }

    public Vector2Di withY(int ny)
    {
        return new Vector2Di(x, ny);
    }

    public Vector2Di add(Vector2Di b)
    {
        return new Vector2Di(x + b.x, y + b.y);
    }

    public Vector2Di subtract(Vector2Di b)
    {
        return new Vector2Di(x - b.x, y - b.y);
    }

    public Vector2Di multiply(int a)
    {
        return new Vector2Di(a * x, a * y);
    }

    public boolean equals(Vector2Di other)
    {
        return other != null && x == other.x && y == other.y;
    }

    @Override
    public boolean equals(Object other)
    {
        return other instanceof Vector2Di vector && equals(vector);
    }

    @Override
    public int hashCode()
    {
        int result = x;
        result = 31 * result + y;
        return result;
    }

    @Override
    public String toString()
    {
        return "<" + x + ", " + y + ">";
    }
}
