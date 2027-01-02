package interiors.commands;

import interiors.planar.Point;
import interiors.rules.Range;
import java.util.List;

/**
A room with the shape of a rectangle.

@param x smallest coordinate of its inner space, as `y`
@param sizeX size of its inner space
*/
public record RoomAdd(
    double x,
    double y,
    double sizeX,
    double sizeY,
    Double height,
    String name,
    Boolean snap,
    Boolean join) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        Range.SIZE.check(sizeX, "The size of the room");
        Range.SIZE.check(sizeY, "The size of the room");
        List<Point> outline = List.of(new Point(x, y), new Point(x + sizeX, y),
            new Point(x + sizeX, y + sizeY), new Point(x, y + sizeY));
        new RoomAddPolygon(outline, height, name, snap, join).apply(editor);
    }
}
