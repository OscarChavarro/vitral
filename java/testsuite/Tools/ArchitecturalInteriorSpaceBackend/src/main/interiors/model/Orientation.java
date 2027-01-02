package interiors.model;

import interiors.planar.Grid;

/**
Angles in degrees. With all of them at zero the front looks to +X, and +Z is up. It is a turn of `roll` around the
front, then `pitch`, which takes the front up, and then `yaw`, counterclockwise from above.
*/
public record Orientation(double yaw, double pitch, double roll)
{
    public static final Orientation FRONT = new Orientation(0.0, 0.0, 0.0);

    public Orientation turned(double angle)
    {
        return new Orientation(normalized(yaw + angle), pitch, roll);
    }

    /** @return the same angle, from 0 to less than 360 */
    public static double normalized(double angle)
    {
        double rest = Grid.cleaned(angle % 360.0);
        return rest < 0.0 ? Grid.cleaned(rest + 360.0) : rest;
    }
}
