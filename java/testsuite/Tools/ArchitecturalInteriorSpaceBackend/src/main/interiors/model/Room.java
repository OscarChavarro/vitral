package interiors.model;

import interiors.planar.Point;
import interiors.planar.Polygons;
import interiors.planar.WallSegment;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Map;
import java.util.SortedMap;

/**
@param corners outline of its inner space, counterclockwise. The wall `wall-3` begins in the corner 3
*/
public record Room(
    String id,
    String name,
    double height,
    List<Corner> corners,
    int nextCorner,
    SortedMap<String, String> materials) implements Space
{
    private static final String WALL_PREFIX = "wall-";

    public Room
    {
        corners = List.copyOf(corners);
        materials = SurfacedElement.sorted(materials);
    }

    /** @param outline simple polygon, in any order */
    public static Room of(String id, String name, double height, List<Point> outline)
    {
        List<Point> ordered = new ArrayList<>(outline);
        if ( Polygons.signedArea(ordered) < 0.0 ) {
            Collections.reverse(ordered);
        }
        return new Room(id, name, height, Space.numbered(ordered), ordered.size() + 1, null);
    }

    public static String wallOf(int corner)
    {
        return WALL_PREFIX + corner;
    }

    @Override
    public Room withCorners(List<Corner> newCorners, int newNextCorner)
    {
        return new Room(id, name, height, newCorners, newNextCorner, materials);
    }

    @Override
    public Room withMaterials(Map<String, String> newMaterials)
    {
        return new Room(id, name, height, corners, nextCorner, SurfacedElement.sorted(newMaterials));
    }

    @Override
    public List<WallSegment> listWalls()
    {
        List<WallSegment> walls = new ArrayList<>();
        for ( int i = 0; i < corners.size(); i++ ) {
            Corner end = corners.get((i + 1) % corners.size());
            walls.add(new WallSegment(
                id, wallOf(corners.get(i).id()), corners.get(i).point(), end.point(), height));
        }
        return walls;
    }
}
