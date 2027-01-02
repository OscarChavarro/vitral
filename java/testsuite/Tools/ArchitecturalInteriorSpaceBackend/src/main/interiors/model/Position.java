package interiors.model;

import interiors.planar.Grid;
import interiors.planar.Point;

/** A point of the environment, in meters; the floor is at z = 0 */
public record Position(double x, double y, double z)
{
    public Point overFloor()
    {
        return new Point(x, y);
    }

    public Position plus(double offsetX, double offsetY, double offsetZ)
    {
        return new Position(Grid.cleaned(x + offsetX), Grid.cleaned(y + offsetY), Grid.cleaned(z + offsetZ));
    }

    /** @return this point turned around a vertical axis, in degrees */
    public Position turnedAround(Position center, double angle)
    {
        double radians = Math.toRadians(angle);
        double armX = x - center.x;
        double armY = y - center.y;
        return center.plus(
            armX * Math.cos(radians) - armY * Math.sin(radians),
            armX * Math.sin(radians) + armY * Math.cos(radians),
            z - center.z);
    }
}
