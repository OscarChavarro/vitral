package interiors.model;

import java.util.List;

/** A material over a part of a wall. What is out of the wall is not seen */
public record Paint(
    String id,
    String name,
    String element,
    String surface,
    List<WallPoint> polygon,
    String material) implements Element
{
    public Paint
    {
        polygon = List.copyOf(polygon);
    }

    /** @param offset how much the polygon goes along the wall */
    public Paint withPlace(String newSurface, double offset)
    {
        return new Paint(id, name, element, newSurface,
            polygon.stream().map(point -> point.movedAlong(offset)).toList(), material);
    }
}
