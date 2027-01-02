package interiors.rules;

import interiors.model.Environment;
import interiors.model.Partition;
import interiors.model.Space;
import interiors.planar.Grid;
import interiors.planar.Point;
import interiors.planar.Polygons;
import interiors.planar.WallSegment;

/** A partition is in the air of its space, and not along its walls */
final class PartitionRules
{
    private PartitionRules()
    {
    }

    static void check(Environment environment)
    {
        environment.list(Partition.class).forEach(partition -> check(environment, partition));
    }

    private static void check(Environment environment, Partition partition)
    {
        String id = partition.id();
        Space space = environment.find(partition.space(), Space.class).orElseThrow(
            () -> new InvalidCommandException(Rule.UNKNOWN_ELEMENT,
                id + " is in " + partition.space() + ", which is not a room nor a corridor", id));
        EnvironmentRules.checkPresent(partition.start(), "start", id);
        EnvironmentRules.checkPresent(partition.end(), "end", id);
        Range.THICKNESS.check(partition.thickness(), "The thickness of " + id, id);
        Range.SIZE.check(partition.height(), "The height of " + id, id);
        Range.SIZE.check(partition.start().distanceTo(partition.end()), "The length of " + id, id);
        if ( partition.height() > space.height() + Grid.TOLERANCE ) {
            throw new InvalidCommandException(Rule.OUT_OF_RANGE,
                id + " is higher than " + space.id(), id, space.id());
        }
        if ( !Polygons.containsSegment(space.outline(), partition.start(), partition.end()) ) {
            throw new InvalidCommandException(Rule.PARTITION_OUTSIDE_SPACE,
                id + " goes out of " + space.id(), id, space.id());
        }
        for ( WallSegment wall : space.listWalls() ) {
            if ( isAlong(partition, wall) ) {
                throw new InvalidCommandException(Rule.PARTITION_IN_WALL,
                    id + " is along " + wall.surface() + " of " + space.id(), id, space.id());
            }
        }
    }

    private static boolean isAlong(Partition partition, WallSegment wall)
    {
        Point direction = partition.end().minus(partition.start()).unit();
        if ( Math.abs(direction.cross(wall.direction())) > Grid.TOLERANCE ||
             Math.abs(wall.depthOf(partition.start())) > partition.thickness() / 2.0 + Grid.TOLERANCE ) {
            return false;
        }
        double first = wall.positionOf(partition.start());
        double second = wall.positionOf(partition.end());
        return Math.min(Math.max(first, second), wall.length()) - Math.max(Math.min(first, second), 0.0) >
            Grid.TOLERANCE;
    }
}
