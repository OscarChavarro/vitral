package interiors.commands;

import interiors.model.Corner;
import interiors.model.Room;
import interiors.planar.Grid;
import interiors.planar.Point;
import interiors.planar.WallSegment;
import interiors.rules.InvalidCommandException;
import interiors.rules.Range;
import interiors.rules.Rule;
import java.util.List;

/**
Moves a wall of a room with its openings.

@param distance to the outside of the room; negative to the inside
*/
public record WallMove(String element, String surface, double distance, Boolean snap) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        Room room = editor.get(element, Room.class, "a room");
        WallSegment wall = room.findWall(surface).orElseThrow(() -> new InvalidCommandException(
            Rule.UNKNOWN_SURFACE, element + " has no wall " + surface, element));
        Range.COORDINATE.check(distance, "The distance", element);
        double movement = distance;
        if ( Values.or(snap, true) ) {
            movement = Grid.snapped(distance);
            Point outward = wall.outward();
            WallSegment moved = new WallSegment(element, surface,
                wall.start().plus(outward, movement), wall.end().plus(outward, movement), wall.height());
            movement += NeighborSnap.distanceFor(editor.current(), moved);
        }
        Point offset = new Point(0.0, 0.0).plus(wall.outward(), movement);
        List<Corner> corners = room.corners().stream().map(corner ->
            corner.point().equals(wall.start()) || corner.point().equals(wall.end()) ?
                new Corner(corner.id(), corner.point().plus(offset.x(), offset.y()).cleaned()) : corner).toList();
        editor.reshape(room, room.withCorners(corners, room.nextCorner()));
    }
}
