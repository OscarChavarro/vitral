package interiors.rules;

import interiors.model.Corner;
import interiors.model.Corridor;
import interiors.model.Environment;
import interiors.model.Join;
import interiors.model.Space;
import interiors.planar.Grid;
import interiors.planar.Point;
import interiors.planar.Polygons;
import interiors.planar.WallSegment;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

/** Rooms and corridors have a simple outline, and a wall between each two of them */
final class SpaceRules
{
    private static final int LARGEST_CORNER_COUNT = 1000;

    private SpaceRules()
    {
    }

    static void check(Environment environment)
    {
        List<Space> spaces = environment.list(Space.class);
        spaces.forEach(SpaceRules::checkShape);
        for ( Join join : environment.joins() ) {
            checkJoin(environment, join);
        }
        List<List<Point>> outlines = spaces.stream().map(Space::outline).toList();
        for ( int i = 0; i < spaces.size(); i++ ) {
            for ( int j = i + 1; j < spaces.size(); j++ ) {
                if ( !Polygons.areFarther(outlines.get(i), outlines.get(j), environment.wallThickness()) ) {
                    checkDistance(environment, spaces.get(i), spaces.get(j));
                }
            }
        }
    }

    private static void checkShape(Space space)
    {
        String id = space.id();
        Range.HEIGHT.check(space.height(), "The height of " + id, id);
        checkCorners(space);
        if ( space instanceof Corridor corridor ) {
            Range.CORRIDOR_WIDTH.check(corridor.width(), "The width of " + id, id);
            checkTurns(corridor);
        }
        List<Point> outline = space.outline();
        if ( !Polygons.isSimple(outline) || Polygons.signedArea(outline) <= 0.0 ) {
            throw new InvalidCommandException(Rule.OUTLINE_NOT_SIMPLE,
                "The outline of " + id + " crosses or touches itself, or is not counterclockwise", id);
        }
        for ( WallSegment wall : space.listWalls() ) {
            Range.SIZE.check(Math.min(wall.length(), Range.SIZE.maximum()),
                "The length of " + wall.surface() + " of " + id, id);
        }
    }

    private static void checkCorners(Space space)
    {
        String id = space.id();
        int needed = space instanceof Corridor ? 2 : 3;
        int count = space.corners().size();
        if ( count < needed || count > LARGEST_CORNER_COUNT ) {
            throw new InvalidCommandException(Rule.OUT_OF_RANGE, id + " has " + count +
                " corners, and it must have from " + needed + " to " + LARGEST_CORNER_COUNT, id);
        }
        Set<Integer> ids = new HashSet<>();
        for ( Corner corner : space.corners() ) {
            Range.COORDINATE.check(corner.x(), "A corner of " + id, id);
            Range.COORDINATE.check(corner.y(), "A corner of " + id, id);
            if ( !ids.add(corner.id()) || corner.id() < 1 || corner.id() >= space.nextCorner() ) {
                throw new InvalidCommandException(Rule.DUPLICATED_ID,
                    "The corner " + corner.id() + " of " + id + " has an id that it cannot have", id);
            }
        }
    }

    /** The sides of a corridor only meet when its axis does not turn back */
    private static void checkTurns(Corridor corridor)
    {
        List<Corner> corners = corridor.corners();
        for ( int i = 1; i < corners.size(); i++ ) {
            Point arrival = corners.get(i).point().minus(corners.get(i - 1).point());
            boolean isTooSharp = arrival.length() < Grid.TOLERANCE;
            if ( !isTooSharp && i + 1 < corners.size() ) {
                Point departure = corners.get(i + 1).point().minus(corners.get(i).point());
                // More than 135 degrees
                isTooSharp = arrival.dot(departure) <
                    -Math.sqrt(0.5) * arrival.length() * departure.length() - Grid.TOLERANCE;
            }
            if ( isTooSharp ) {
                throw new InvalidCommandException(Rule.OUTLINE_NOT_SIMPLE, corridor.id() +
                    " turns back at its point " + corners.get(i).id(), corridor.id());
            }
        }
    }

    private static void checkJoin(Environment environment, Join join)
    {
        for ( String id : new String[] {join.first(), join.second()} ) {
            if ( environment.find(id, Space.class).isEmpty() ) {
                throw new InvalidCommandException(Rule.UNKNOWN_ELEMENT,
                    "A join has " + id + ", which is not a room nor a corridor");
            }
        }
        if ( join.first().equals(join.second()) ) {
            throw new InvalidCommandException(Rule.MALFORMED, join.first() + " is joined with itself");
        }
    }

    private static void checkDistance(Environment environment, Space first, Space second)
    {
        if ( environment.areJoined(first.id(), second.id()) ) {
            return;
        }
        double distance = Polygons.distance(first.outline(), second.outline());
        if ( distance < environment.wallThickness() - Grid.TOLERANCE ) {
            String problem = distance == 0.0 ? " overlap or touch" :
                " have only " + Grid.cleaned(distance) + " m between them, and a wall needs " +
                environment.wallThickness();
            throw new InvalidCommandException(Rule.SPACES_TOO_NEAR,
                first.id() + " and " + second.id() + problem, first.id(), second.id());
        }
    }
}
