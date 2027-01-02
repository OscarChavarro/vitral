package interiors.model;

import interiors.planar.Grid;

/** A point of a wall, seen from the air: meters along it and over the floor */
public record WallPoint(double distance, double height)
{
    public WallPoint movedAlong(double offset)
    {
        return new WallPoint(Grid.cleaned(distance + offset), height);
    }
}
