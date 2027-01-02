package interiors.model;

import interiors.planar.Point;

/** A corner of a room or of the axis of a corridor. Its id does not change when other corners come or go */
public record Corner(int id, double x, double y)
{
    public Corner(int id, Point point)
    {
        this(id, point.x(), point.y());
    }

    public Point point()
    {
        return new Point(x, y);
    }
}
