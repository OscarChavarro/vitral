package vsdk.toolkit.mathCore.linealAlgebra;

/**
An axis aligned rectangle of the plane with integer corners: the points
whose coordinates are between those of `minimum` and those of `maximum`,
both included.

As `Vector2Di`, the class does not know the unit of the coordinates. It does
not check that the minimum is below the maximum: a rectangle read from a file
is kept as it was written.
*/
public final class Bounds2Di
{
    private final Vector2Di minimum;
    private final Vector2Di maximum;

    public Bounds2Di()
    {
        this(new Vector2Di(), new Vector2Di());
    }

    public Bounds2Di(Vector2Di minimumCorner, Vector2Di maximumCorner)
    {
        minimum = minimumCorner;
        maximum = maximumCorner;
    }

    public Vector2Di getMinimum()
    {
        return minimum;
    }

    public Vector2Di getMaximum()
    {
        return maximum;
    }

    public int getWidth()
    {
        return maximum.x() - minimum.x();
    }

    public int getHeight()
    {
        return maximum.y() - minimum.y();
    }

    public boolean contains(Vector2Di point)
    {
        return point.x() >= minimum.x() && point.x() <= maximum.x() && point.y() >= minimum.y() &&
            point.y() <= maximum.y();
    }

    public boolean equals(Bounds2Di other)
    {
        return other != null && minimum.equals(other.minimum) && maximum.equals(other.maximum);
    }

    @Override
    public boolean equals(Object other)
    {
        return other instanceof Bounds2Di bounds && equals(bounds);
    }

    @Override
    public int hashCode()
    {
        return 31 * minimum.hashCode() + maximum.hashCode();
    }

    @Override
    public String toString()
    {
        return "[<" + minimum.x() + ", " + minimum.y() + ">, <" + maximum.x() + ", " + maximum.y() + ">]";
    }
}
