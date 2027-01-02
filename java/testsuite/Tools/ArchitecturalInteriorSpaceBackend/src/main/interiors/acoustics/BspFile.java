package interiors.acoustics;

import interiors.shape.Slot;
import java.util.List;

/**
The content of `bsp.json`. What is named by a number is in the list of its kind, from 0.

@param tolerance in meters: what is nearer than it to a plane is on the plane
@param splitWeight how the planes were chosen: what it costs to cut a polygon
@param domain the box that was divided: its lowest corner, and then the highest one
@param planes a, b, c and d of ax + by + cz + d = 0, where a, b and c have length 1. The front is where it is positive
@param nodes plane, front and back of each one. A node is its number, and a leaf -1 less its number. The first one is
the root; without nodes, it is the leaf 0
*/
record BspFile(String version, double tolerance, double splitWeight, AcousticSettings settings, BspExport counts,
    double[] domain, List<double[]> planes, List<int[]> nodes, List<Leaf> leaves, List<Polygon> polygons)
{
    /**
    @param bounds as the domain
    @param polygons the ones that have a part in its walls
    */
    record Leaf(CellKind kind, double[] bounds, List<Integer> polygons)
    {
    }

    /** @param corners x, y and z of each one, counterclockwise from the air */
    record Polygon(int plane, String acoustic, List<Slot> surfaces, List<double[]> corners)
    {
    }
}
