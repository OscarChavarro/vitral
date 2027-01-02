package interiors.commands;

import interiors.model.Corridor;
import interiors.planar.Point;
import interiors.rules.EnvironmentRules;
import java.util.ArrayList;
import java.util.List;

/**
@param axis points of its axis. The first and the last one can be inside a room: the corridor goes until its
wall
@param openStart whether it has a passage to the space where it begins; true by default, as `openEnd`
@param snap false to put it out of the grid, and without going to the walls that are near; true by default
@param join whether it can overlap other spaces, and be one with them
*/
public record CorridorAdd(
    List<Point> axis,
    Double width,
    Double height,
    String name,
    Boolean openStart,
    Boolean openEnd,
    Boolean snap,
    Boolean join) implements Command
{
    private static final double DEFAULT_WIDTH = 1.6;

    public CorridorAdd
    {
        axis = List.copyOf(axis);
    }

    @Override
    public void apply(EnvironmentEditor editor)
    {
        boolean isSnapped = Values.or(snap, true);
        boolean isJoined = Values.or(join, false);
        List<Point> points = new ArrayList<>(
            axis.stream().map(isSnapped ? Point::snapped : Point::cleaned).toList());
        if ( isSnapped && !isJoined && points.size() >= 2 ) {
            CorridorEnds.bringToWalls(editor.current(), points);
        }
        Corridor corridor = Corridor.of(editor.newId("corridor"), editor.nameOr(name, "Corridor"),
            Values.or(height, editor.current().defaultHeight()), Values.or(width, DEFAULT_WIDTH), points);
        editor.put(corridor);
        if ( isJoined ) {
            editor.joinWithNeighbors(corridor);
        }
        // Openings are only put in a corridor that is right
        EnvironmentRules.check(editor.current());
        if ( Values.or(openStart, true) ) {
            CorridorEnds.open(editor, corridor, Corridor.START);
        }
        if ( Values.or(openEnd, true) ) {
            CorridorEnds.open(editor, corridor, Corridor.END);
        }
    }
}
