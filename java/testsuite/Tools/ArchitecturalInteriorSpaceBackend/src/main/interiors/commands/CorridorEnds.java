package interiors.commands;

import interiors.model.Corridor;
import interiors.model.Environment;
import interiors.model.Opening;
import interiors.model.OpeningKind;
import interiors.model.Space;
import interiors.planar.Grid;
import interiors.planar.Point;
import interiors.planar.Polygons;
import interiors.planar.WallSegment;
import interiors.rules.InvalidCommandException;
import interiors.rules.OpeningRules;
import interiors.rules.OpeningSide;
import interiors.rules.Rule;
import java.util.List;

/** The two ends of a corridor arrive to the walls of other spaces, and open there */
final class CorridorEnds
{
    /** An end goes to a wall that is at this many thicknesses, at most */
    private static final double REACH_THICKNESSES = 3.0;

    private CorridorEnds()
    {
    }

    /** Changes the first and the last point of an axis, so that one wall is between them and their space */
    static void bringToWalls(Environment environment, List<Point> axis)
    {
        int last = axis.size() - 1;
        axis.set(last, arrival(environment, axis.get(last - 1), axis.get(last)));
        axis.set(0, arrival(environment, axis.get(1), axis.get(0)));
    }

    private static Point arrival(Environment environment, Point from, Point end)
    {
        double length = from.distanceTo(end);
        if ( length < Grid.TOLERANCE ) {
            return end;
        }
        Point direction = end.minus(from).unit();
        double thickness = environment.wallThickness();
        double nearest = Double.POSITIVE_INFINITY;
        for ( Space space : environment.list(Space.class) ) {
            // A corridor that begins in the same space has its own problem
            if ( Polygons.contains(space.outline(), from) ) {
                continue;
            }
            for ( WallSegment wall : space.listWalls() ) {
                double approach = -direction.dot(wall.outward());
                double distance = approach < Grid.TOLERANCE ? -1.0 : wall.depthOf(from) / approach;
                double position = wall.positionOf(from.plus(direction, distance));
                if ( distance > 0.0 && position >= 0.0 && position <= wall.length() ) {
                    nearest = Math.min(nearest, distance);
                }
            }
        }
        boolean isNear = nearest < length + REACH_THICKNESSES * thickness && nearest > thickness;
        return isNear ? from.plus(direction, nearest - thickness).cleaned() : end;
    }

    /** Puts a passage in an end, when a space is in front of the whole of it */
    static void open(EnvironmentEditor editor, Corridor corridor, String end)
    {
        double width = Grid.cleaned(corridor.width() - 2.0 * OpeningRules.MARGIN);
        double height = Math.min(OpeningKind.PASSAGE.getDefaultHeight(), corridor.height());
        Environment environment = editor.current();
        Opening passage = new Opening("passage", "", OpeningKind.PASSAGE, corridor.id(), end,
            OpeningRules.MARGIN, width, height, 0.0, null, null);
        boolean isOpen;
        try {
            isOpen = !OpeningSide.of(environment, passage).isOutside();
        }
        catch ( InvalidCommandException e ) {
            if ( e.getRule() == Rule.OPENING_WITHOUT_WALL ) {
                // It is joined there, without a wall to open
                return;
            }
            isOpen = false;
        }
        if ( !isOpen ) {
            editor.addNotice("The " + end + " of " + corridor.id() + " is closed: no room is in front of it");
            return;
        }
        new OpeningAdd(OpeningKind.PASSAGE, corridor.id(), end, OpeningRules.MARGIN, width, height,
            null, null, null, false).apply(editor);
    }
}
