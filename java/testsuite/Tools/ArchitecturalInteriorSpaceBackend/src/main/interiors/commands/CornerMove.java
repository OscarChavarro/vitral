package interiors.commands;

import interiors.model.Corner;
import interiors.model.Space;
import interiors.planar.Point;

/** Moves a corner of a room, or a point of the axis of a corridor */
public record CornerMove(String element, int corner, double x, double y, Boolean snap) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        Space space = editor.get(element, Space.class, "a room nor a corridor");
        Corners.indexOf(space, corner);
        Point place = Values.or(snap, true) ? new Point(x, y).snapped() : new Point(x, y).cleaned();
        editor.reshape(space, space.withCorners(space.corners().stream()
            .map(each -> each.id() == corner ? new Corner(corner, place) : each).toList(), space.nextCorner()));
    }
}
