package interiors.acoustics;

import interiors.shape.Slot;
import java.util.List;

/**
A convex part of a divided space.

@param bounds its lowest corner, and then the highest one
@param volume in cubic meters
@param walls the polygons of the building or of the furniture that it has in its sides; where it has none, the sound
goes on to another cell
*/
public record SpaceCell(int leaf, CellKind kind, double[] bounds, double volume, List<Wall> walls)
{
    /** @param polygon its number in the file */
    public record Wall(int polygon, String acoustic, List<Slot> surfaces)
    {
    }
}
