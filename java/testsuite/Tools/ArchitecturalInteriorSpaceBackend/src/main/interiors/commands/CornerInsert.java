package interiors.commands;

import interiors.model.Corner;
import interiors.model.Corridor;
import interiors.model.Space;
import interiors.planar.Point;
import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;
import java.util.ArrayList;
import java.util.List;

/**
Divides a wall of a room, or a part of a corridor, in two.

@param after the corner where the wall begins
@param distance from that corner to the new one
*/
public record CornerInsert(String element, int after, double distance) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        Space space = editor.get(element, Space.class, "a room nor a corridor");
        List<Corner> corners = new ArrayList<>(space.corners());
        int index = Corners.indexOf(space, after);
        if ( space instanceof Corridor && index == corners.size() - 1 ) {
            throw new InvalidCommandException(Rule.OUT_OF_RANGE,
                "The axis of " + element + " ends in the point " + after, element);
        }
        Point start = corners.get(index).point();
        Point end = corners.get((index + 1) % corners.size()).point();
        Point place = start.plus(end.minus(start).unit(), distance).cleaned();
        corners.add(index + 1, new Corner(space.nextCorner(), place));
        editor.reshape(space, space.withCorners(corners, space.nextCorner() + 1));
    }
}
