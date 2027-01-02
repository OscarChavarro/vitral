package interiors.shape;

import interiors.planar.Point;
import java.util.List;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerConstructions;

/**
A vertical prism that takes part in a boolean.

@param outline counterclockwise
*/
record Prism(List<Point> outline, double bottom, double top)
{
    PolyhedralBoundedSolid toSolid()
    {
        return PolyhedralBoundedSolidEulerConstructions.createExtrudedLamina(
            Outlines.flat(outline, bottom), top - bottom);
    }
}
