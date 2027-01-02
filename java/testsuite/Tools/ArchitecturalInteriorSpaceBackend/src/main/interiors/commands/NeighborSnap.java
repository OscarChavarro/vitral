package interiors.commands;

import interiors.model.Environment;
import interiors.model.Space;
import interiors.planar.Grid;
import interiors.planar.Point;
import interiors.planar.WallSegment;
import java.util.List;

/**
Brings a space that is near another one to the place where only one wall is between them, and not two walls
with a slit.
*/
final class NeighborSnap
{
    /** A wall moves this many thicknesses, at most */
    private static final double REACH_THICKNESSES = 2.0;

    private NeighborSnap()
    {
    }

    /** @return the movement for the space, which is zero when nothing is near */
    static Point offsetFor(Environment environment, Space space)
    {
        Step first = nearestStep(environment, space.listWalls(), null);
        if ( first == null ) {
            return new Point(0.0, 0.0);
        }
        Point offset = first.offset();
        // A space can have a neighbor in each axis
        Step second = nearestStep(environment, space.movedBy(offset.x(), offset.y()).listWalls(), first.normal());
        return second == null ? offset : offset.plus(second.offset(), 1.0);
    }

    /** @return how much a wall goes outwards to be at one thickness from the wall in front of it */
    static double distanceFor(Environment environment, WallSegment wall)
    {
        Step step = nearestStep(environment, List.of(wall), null);
        return step == null ? 0.0 : step.distance();
    }

    /** @param perpendicular the steps are only across this direction; null for any */
    private static Step nearestStep(Environment environment, List<WallSegment> walls, Point perpendicular)
    {
        double thickness = environment.wallThickness();
        Step nearest = null;
        for ( WallSegment wall : walls ) {
            Point normal = wall.outward();
            if ( perpendicular != null && Math.abs(normal.dot(perpendicular)) > Grid.TOLERANCE ) {
                continue;
            }
            for ( Space other : environment.list(Space.class) ) {
                if ( other.id().equals(wall.element()) ) {
                    continue;
                }
                for ( WallSegment opposite : other.listWalls() ) {
                    double distance = wall.depthOf(opposite.start()) - thickness;
                    if ( isInFront(wall, opposite) &&
                         Math.abs(distance) < REACH_THICKNESSES * thickness + Grid.TOLERANCE &&
                         (nearest == null || Math.abs(distance) < Math.abs(nearest.distance())) ) {
                        nearest = new Step(normal, distance);
                    }
                }
            }
        }
        return nearest;
    }

    private static boolean isInFront(WallSegment wall, WallSegment opposite)
    {
        return wall.isOpposite(opposite) &&
            Math.min(wall.positionOf(opposite.start()), wall.length()) -
                Math.max(wall.positionOf(opposite.end()), 0.0) > Grid.TOLERANCE;
    }

    private record Step(Point normal, double distance)
    {
        Point offset()
        {
            return new Point(0.0, 0.0).plus(normal, distance);
        }
    }
}
