package interiors.shape;

import interiors.planar.Point;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** Polygons of the floor, and the ones of space that are made from them */
final class Outlines
{
    private Outlines()
    {
    }

    /** @return the polygon at a height, which looks up when the outline is counterclockwise */
    static ArrayList<Vector3Dd> flat(List<Point> outline, double height)
    {
        ArrayList<Vector3Dd> polygon = new ArrayList<>();
        outline.forEach(point -> polygon.add(new Vector3Dd(point.x(), point.y(), height)));
        return polygon;
    }

    /** @return a vertical rectangle, which looks to the right of who goes from `from` to `to` */
    static ArrayList<Vector3Dd> upright(Point from, Point to, double bottom, double top)
    {
        return new ArrayList<>(List.of(
            new Vector3Dd(from.x(), from.y(), bottom), new Vector3Dd(to.x(), to.y(), bottom),
            new Vector3Dd(to.x(), to.y(), top), new Vector3Dd(from.x(), from.y(), top)));
    }

    static List<Point> reversed(List<Point> outline)
    {
        List<Point> result = new ArrayList<>(outline);
        Collections.reverse(result);
        return result;
    }
}
