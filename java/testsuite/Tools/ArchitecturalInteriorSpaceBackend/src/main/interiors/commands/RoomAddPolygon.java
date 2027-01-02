package interiors.commands;

import interiors.model.Room;
import interiors.planar.Point;
import java.util.List;

/**
@param outline inner space of the room
@param snap false to put it out of the grid, and without going to the walls that are near; true by default
@param join whether it can overlap other spaces, and be one with them
*/
public record RoomAddPolygon(
    List<Point> outline,
    Double height,
    String name,
    Boolean snap,
    Boolean join) implements Command
{
    public RoomAddPolygon
    {
        outline = List.copyOf(outline);
    }

    @Override
    public void apply(EnvironmentEditor editor)
    {
        Room room = Room.of(editor.newId("room"), editor.nameOr(name, "Room"),
            Values.or(height, editor.current().defaultHeight()),
            outline.stream().map(Values.or(snap, true) ? Point::snapped : Point::cleaned).toList());
        editor.put(SpacePlacement.placed(editor, room, Values.or(snap, true), Values.or(join, false)));
    }
}
