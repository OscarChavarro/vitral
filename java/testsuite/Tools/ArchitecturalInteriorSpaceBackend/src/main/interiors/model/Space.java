package interiors.model;

import interiors.planar.Point;
import interiors.planar.WallSegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;

/** A volume of inner air with a flat floor and straight walls */
public sealed interface Space extends SurfacedElement
    permits Room, Corridor
{
    String WALLS = "walls";

    double height();

    List<Corner> corners();

    /** @return the id for its next corner: one that was removed does not give its id to another */
    int nextCorner();

    Space withCorners(List<Corner> newCorners, int newNextCorner);

    /** @return the inner sides of its walls, counterclockwise */
    List<WallSegment> listWalls();

    default List<Point> outline()
    {
        return listWalls().stream().map(WallSegment::start).toList();
    }

    default Optional<WallSegment> findWall(String surface)
    {
        return listWalls().stream().filter(wall -> wall.surface().equals(surface)).findFirst();
    }

    default Space movedBy(double offsetX, double offsetY)
    {
        return withCorners(corners().stream()
            .map(corner -> new Corner(corner.id(), corner.point().plus(offsetX, offsetY).cleaned()))
            .toList(), nextCorner());
    }

    @Override
    default List<Surface> listSurfaces()
    {
        List<Surface> surfaces = new ArrayList<>();
        surfaces.add(Surface.of("floor", null, SurfaceKind.FLOOR));
        surfaces.add(Surface.of("ceiling", null, SurfaceKind.CEILING));
        for ( WallSegment wall : listWalls() ) {
            surfaces.add(new Surface(wall.surface(), WALLS, SurfaceKind.WALL, wall.length(), wall.height()));
        }
        return surfaces;
    }

    /** @return corners with the ids 1, 2, 3... */
    static List<Corner> numbered(List<Point> points)
    {
        List<Corner> corners = new ArrayList<>();
        for ( Point point : points ) {
            corners.add(new Corner(corners.size() + 1, point));
        }
        return corners;
    }
}
