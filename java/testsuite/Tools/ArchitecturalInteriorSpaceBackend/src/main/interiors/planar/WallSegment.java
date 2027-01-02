package interiors.planar;

import java.util.List;

/**
The inner side of a wall of a space, seen from above. The air is at its left.

@param element the space
@param surface the name of the wall in that space
*/
public record WallSegment(String element, String surface, Point start, Point end, double height)
{
    public double length()
    {
        return start.distanceTo(end);
    }

    public Point direction()
    {
        return end.minus(start).unit();
    }

    /** @return the direction that goes into the wall */
    public Point outward()
    {
        return direction().right();
    }

    public Point pointAt(double distance)
    {
        return start.plus(direction(), distance);
    }

    /** @return the distance along the wall of the nearest point of its line */
    public double positionOf(Point point)
    {
        return point.minus(start).dot(direction());
    }

    /** @return how far into the wall a point is */
    public double depthOf(Point point)
    {
        return point.minus(start).dot(outward());
    }

    public boolean isOpposite(WallSegment other)
    {
        return direction().dot(other.direction()) < 0.0 &&
            Math.abs(direction().cross(other.direction())) < Grid.TOLERANCE;
    }

    /** @return the rectangle that a part of the wall has over the floor, from its inner side */
    public List<Point> footprint(double from, double to, double depth)
    {
        Point outward = outward();
        return List.of(pointAt(from), pointAt(from).plus(outward, depth),
            pointAt(to).plus(outward, depth), pointAt(to));
    }
}
