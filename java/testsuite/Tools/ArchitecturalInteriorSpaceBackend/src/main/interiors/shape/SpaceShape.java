package interiors.shape;

import interiors.planar.Point;
import java.util.List;

/**
The solids of a room or a corridor, before any boolean.

@param outer the space with its walls, its floor and its ceiling
@param courtyards what is taken out of `outer`
@param inner its air
@param partitions what is taken out of `inner`
@param joined the spaces that are one with it
*/
record SpaceShape(String id, Prism outer, List<Prism> courtyards, Prism inner, List<Prism> partitions,
    List<String> joined)
{
    /** @return a point that does not change when other spaces do */
    Point place()
    {
        double smallestX = inner.outline().stream().mapToDouble(Point::x).min().orElseThrow();
        double smallestY = inner.outline().stream().mapToDouble(Point::y).min().orElseThrow();
        return new Point(smallestX, smallestY);
    }
}
