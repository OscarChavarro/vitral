package interiors.planar;

/** A point of the floor, in meters */
public record Point(double x, double y)
{
    public Point plus(double offsetX, double offsetY)
    {
        return new Point(x + offsetX, y + offsetY);
    }

    public Point plus(Point direction, double distance)
    {
        return new Point(x + direction.x * distance, y + direction.y * distance);
    }

    public Point minus(Point other)
    {
        return new Point(x - other.x, y - other.y);
    }

    public double dot(Point other)
    {
        return x * other.x + y * other.y;
    }

    public double cross(Point other)
    {
        return x * other.y - y * other.x;
    }

    public double length()
    {
        return Math.hypot(x, y);
    }

    public double distanceTo(Point other)
    {
        return minus(other).length();
    }

    public Point unit()
    {
        double length = length();
        return new Point(x / length, y / length);
    }

    /** @return this direction turned 90 degrees clockwise */
    public Point right()
    {
        return new Point(y, -x);
    }

    /** @return this point without the noise of the last digits */
    public Point cleaned()
    {
        return new Point(Grid.cleaned(x), Grid.cleaned(y));
    }

    /** @return the nearest point of the grid */
    public Point snapped()
    {
        return new Point(Grid.snapped(x), Grid.snapped(y));
    }
}
