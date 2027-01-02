package interiors.model;

import interiors.planar.Point;
import interiors.planar.WallSegment;
import java.util.List;
import java.util.Map;
import java.util.SortedMap;

/**
A wall inside a room or a corridor. A low one is a counter.

@param space where it is
@param start its axis goes from here to `end`
*/
public record Partition(
    String id,
    String name,
    String space,
    Point start,
    Point end,
    double thickness,
    double height,
    SortedMap<String, String> materials) implements SurfacedElement
{
    private static final String SIDES = "sides";

    public Partition
    {
        materials = SurfacedElement.sorted(materials);
    }

    @Override
    public Partition withMaterials(Map<String, String> newMaterials)
    {
        return new Partition(id, name, space, start, end, thickness, height, SurfacedElement.sorted(newMaterials));
    }

    public Partition movedBy(double offsetX, double offsetY)
    {
        return new Partition(id, name, space, start.plus(offsetX, offsetY).cleaned(),
            end.plus(offsetX, offsetY).cleaned(), thickness, height, materials);
    }

    /** @return its side at the left of the axis, as a wall whose depth is the thickness */
    public WallSegment leftSide()
    {
        Point left = end.minus(start).unit().right();
        double distance = -thickness / 2.0;
        return new WallSegment(id, "left", start.plus(left, distance), end.plus(left, distance), height);
    }

    /** @return its other side, in the contrary sense, so that the air is at its left too */
    public WallSegment rightSide()
    {
        WallSegment left = leftSide();
        return new WallSegment(id, "right", left.end().plus(left.outward(), thickness),
            left.start().plus(left.outward(), thickness), height);
    }

    public List<Point> footprint()
    {
        WallSegment side = leftSide();
        return side.footprint(0.0, side.length(), thickness);
    }

    @Override
    public List<Surface> listSurfaces()
    {
        double length = start.distanceTo(end);
        return List.of(
            new Surface("left", SIDES, SurfaceKind.PARTITION, length, height),
            new Surface("right", SIDES, SurfaceKind.PARTITION, length, height),
            Surface.of("start", SIDES, SurfaceKind.PARTITION),
            Surface.of("end", SIDES, SurfaceKind.PARTITION),
            Surface.of("top", SIDES, SurfaceKind.PARTITION));
    }
}
