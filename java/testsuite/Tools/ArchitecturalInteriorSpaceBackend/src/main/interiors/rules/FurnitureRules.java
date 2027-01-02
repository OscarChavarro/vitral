package interiors.rules;

import java.util.ArrayList;
import java.util.List;
import java.util.Map;

import interiors.catalog.FurnitureKind;
import interiors.catalog.FurnitureParameter;
import interiors.catalog.FurniturePlace;
import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.model.Opening;
import interiors.model.OpeningKind;
import interiors.model.Partition;
import interiors.model.Space;
import interiors.planar.Grid;
import interiors.planar.Point;
import interiors.planar.Polygons;

/**
A piece of furniture is of the catalog, whole in one space, and not in the place of something else. Its parts are
compared one by one, so that a chair can be under a table. To touch is allowed.
*/
final class FurnitureRules
{
    /** Two pieces can share this, so that the ones that touch do not meet */
    private static final double SHARED = 1.0e-3;
    /** What stays free at each side of a door */
    private static final double DOOR_REACH = 0.6;
    /** A piece of a wall that is at this distance of an opening is over it */
    private static final double WALL_REACH = 0.01;

    private final Environment environment;
    private final List<Zone> zones = new ArrayList<>();
    private final List<Body> bodies = new ArrayList<>();

    /** Where a piece cannot be, in front of an opening */
    private record Zone(Opening opening, List<Point> outline, boolean isForAll)
    {
    }

    /** @param insets the outlines of its parts, a little smaller */
    private record Body(String id, FurnitureBody shape, List<List<Point>> insets)
    {
    }

    private FurnitureRules(Environment environment)
    {
        this.environment = environment;
    }

    static void check(Environment environment)
    {
        List<Furniture> pieces = environment.list(Furniture.class);
        if ( !pieces.isEmpty() ) {
            new FurnitureRules(environment).checkAll(pieces);
        }
    }

    private void checkAll(List<Furniture> pieces)
    {
        for ( Opening opening : environment.list(Opening.class) ) {
            boolean isForAll = opening.kind() != OpeningKind.WINDOW;
            zones.add(new Zone(opening,
                OpeningSide.zoneOf(environment, opening, isForAll ? DOOR_REACH : WALL_REACH), isForAll));
        }
        for ( Furniture piece : pieces ) {
            checkValues(piece);
            FurnitureBody shape = FurnitureBody.of(piece);
            Body body = new Body(piece.id(), shape,
                shape.parts().stream().map(part -> insetOf(part.outline())).toList());
            checkSpace(piece, body);
            checkPartitions(body);
            checkOpenings(body);
            bodies.forEach(other -> checkApart(body, other));
            bodies.add(body);
        }
    }

    private static void checkValues(Furniture piece)
    {
        String id = piece.id();
        FurnitureKind kind = piece.findKind().orElseThrow(() -> new InvalidCommandException(
            Rule.UNKNOWN_FURNITURE, id + " is a " + piece.kind() + ", which is not in the catalog", id));
        ContentRules.checkPosition(piece.position(), id);
        Range.ANGLE.check(piece.yaw(), "The angle of " + id, id);
        for ( Map.Entry<String, Double> size : piece.parameters().entrySet() ) {
            FurnitureParameter parameter = kind.parameters().stream()
                .filter(each -> each.name().equals(size.getKey())).findFirst()
                .orElseThrow(() -> new InvalidCommandException(Rule.MALFORMED,
                    id + " has no " + size.getKey() + "; it has " +
                    String.join(", ", kind.parameters().stream().map(FurnitureParameter::name).toList()), id));
            EnvironmentRules.checkPresent(size.getValue(), size.getKey(), id);
            new Range(parameter.minimum(), parameter.maximum())
                .check(size.getValue(), "The " + size.getKey() + " of " + id, id);
        }
        if ( kind.place() == FurniturePlace.FLOOR && piece.position().z() > Grid.TOLERANCE ) {
            throw new InvalidCommandException(Rule.OUT_OF_RANGE, id + " is over the floor", id);
        }
    }

    private void checkSpace(Furniture piece, Body body)
    {
        String id = body.id();
        Space space = environment.list(Space.class).stream()
            .filter(each -> Polygons.contains(each.outline(), piece.position().overFloor())).findFirst()
            .orElseThrow(() -> new InvalidCommandException(
                Rule.OUTSIDE_SPACES, id + " is not inside a room nor a corridor", id));
        if ( body.shape().kind().place() == FurniturePlace.WALL ) {
            double top = WallMount.findWall(environment, piece).orElseThrow(() -> new InvalidCommandException(
                Rule.FURNITURE_NEEDS_WALL, id + " has no wall behind its whole width", id)).height();
            if ( body.shape().top() > top + Grid.TOLERANCE ) {
                throw new InvalidCommandException(Rule.FURNITURE_NEEDS_WALL, id + " is higher than its wall", id);
            }
        }
        if ( body.shape().top() > space.height() + Grid.TOLERANCE ) {
            throw new InvalidCommandException(
                Rule.OUT_OF_RANGE, id + " is higher than " + space.id(), id, space.id());
        }
        for ( List<Point> inset : body.insets() ) {
            for ( int i = 0; i < inset.size(); i++ ) {
                if ( !Polygons.containsSegment(space.outline(), inset.get(i), inset.get((i + 1) % inset.size())) ) {
                    throw new InvalidCommandException(Rule.FURNITURE_NEEDS_PLACE,
                        id + " goes into a wall of " + space.id(), id, space.id());
                }
            }
        }
    }

    private void checkPartitions(Body body)
    {
        for ( Partition partition : environment.list(Partition.class) ) {
            if ( meets(body, partition.footprint(), 0.0, partition.height()) ) {
                throw new InvalidCommandException(Rule.FURNITURE_NEEDS_PLACE,
                    body.id() + " goes into " + partition.id(), body.id(), partition.id());
            }
        }
    }

    private void checkOpenings(Body body)
    {
        boolean isOnWall = body.shape().kind().place() == FurniturePlace.WALL;
        for ( Zone zone : zones ) {
            Opening opening = zone.opening();
            if ( (zone.isForAll() || isOnWall) && meets(body, zone.outline(), opening.sill(), opening.top()) ) {
                throw new InvalidCommandException(Rule.FURNITURE_BLOCKS_OPENING,
                    body.id() + " is in the way of " + opening.id(), body.id(), opening.id());
            }
        }
    }

    private static void checkApart(Body body, Body other)
    {
        if ( Polygons.areFarther(body.shape().outline(), other.shape().outline(), 0.0) ) {
            return;
        }
        for ( PlanOutline part : other.shape().parts() ) {
            if ( meets(body, part.outline(), part.bottom(), part.top()) ) {
                throw new InvalidCommandException(Rule.FURNITURE_NEEDS_PLACE,
                    body.id() + " goes into " + other.id(), body.id(), other.id());
            }
        }
    }

    private static boolean meets(Body body, List<Point> outline, double bottom, double top)
    {
        if ( Polygons.areFarther(body.shape().outline(), outline, 0.0) ) {
            return false;
        }
        for ( int i = 0; i < body.insets().size(); i++ ) {
            PlanOutline part = body.shape().parts().get(i);
            if ( part.bottom() < top - SHARED && bottom < part.top() - SHARED &&
                 Polygons.distance(body.insets().get(i), outline) == 0.0 ) {
                return true;
            }
        }
        return false;
    }

    /** @return a convex outline with its corners moved to its center */
    private static List<Point> insetOf(List<Point> outline)
    {
        double sumX = outline.stream().mapToDouble(Point::x).sum();
        double sumY = outline.stream().mapToDouble(Point::y).sum();
        Point center = new Point(sumX / outline.size(), sumY / outline.size());
        return outline.stream()
            .map(corner -> corner.plus(center.minus(corner).unit(), 2.0 * SHARED)).toList();
    }
}
