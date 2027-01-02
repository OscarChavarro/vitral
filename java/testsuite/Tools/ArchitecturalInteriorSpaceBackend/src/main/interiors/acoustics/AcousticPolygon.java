package interiors.acoustics;

import interiors.shape.Slot;
import java.util.List;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
A convex polygon that the sound finds.

@param surfaces the ones of the environment that have a part in it: neighbors that sound the same are one polygon.
Empty for the outside of the building
@param acoustic name of its material for the sound
@param corners counterclockwise from the air
*/
public record AcousticPolygon(List<Slot> surfaces, String acoustic, List<Vector3Dd> corners)
{
}
