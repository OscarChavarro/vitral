package interiors.shape;

import interiors.model.Partition;
import interiors.model.Space;
import interiors.planar.Grid;
import interiors.planar.Point;
import interiors.planar.Polygons;
import interiors.planar.WallSegment;
import java.util.List;

/**
The floor that a partition takes. An end that is in a wall of its space goes into it, so that an oblique
partition has no gap there.

@param side its left side, whose depth is the thickness
*/
record PartitionShape(Partition partition, WallSegment side)
{
    private static final double LONGEST_EXTENSION = 5.0;
    private static final double SMALLEST_COSINE = 1.0e-3;

    static PartitionShape of(Partition partition, Space space)
    {
        double atStart = extensionOf(partition, partition.start(), space);
        double atEnd = extensionOf(partition, partition.end(), space);
        WallSegment left = partition.leftSide();
        return new PartitionShape(partition, new WallSegment(left.element(), left.surface(),
            left.pointAt(-atStart), left.pointAt(left.length() + atEnd), left.height()));
    }

    boolean reaches(double height)
    {
        return partition.height() > height - Grid.TOLERANCE;
    }

    List<Point> footprint()
    {
        return side.footprint(0.0, side.length(), partition.thickness());
    }

    boolean touches(List<Point> outline)
    {
        return Polygons.distance(footprint(), outline) == 0.0;
    }

    private static double extensionOf(Partition partition, Point end, Space space)
    {
        Point direction = partition.end().minus(partition.start()).unit();
        double longest = 0.0;
        for ( WallSegment wall : space.listWalls() ) {
            double position = wall.positionOf(end);
            if ( Math.abs(wall.depthOf(end)) < Grid.TOLERANCE &&
                 position > -Grid.TOLERANCE && position < wall.length() + Grid.TOLERANCE ) {
                double cosine = Math.abs(direction.dot(wall.outward()));
                double sine = Math.abs(direction.cross(wall.outward()));
                if ( cosine > SMALLEST_COSINE ) {
                    longest = Math.max(longest, partition.thickness() / 2.0 * sine / cosine);
                }
            }
        }
        return Math.min(longest, LONGEST_EXTENSION);
    }
}
