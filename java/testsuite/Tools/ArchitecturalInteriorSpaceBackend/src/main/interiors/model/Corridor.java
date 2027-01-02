package interiors.model;

import interiors.planar.Point;
import interiors.planar.WallSegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.SortedMap;

/**
@param width of its inner space
@param corners points of its axis. The walls `right-3` and `left-3` are at the sides of the part that begins
in the point 3, seen from it; `start` and `end` close the corridor
*/
public record Corridor(
    String id,
    String name,
    double height,
    double width,
    List<Corner> corners,
    int nextCorner,
    SortedMap<String, String> materials) implements Space
{
    public static final String START = "start";
    public static final String END = "end";

    public Corridor
    {
        corners = List.copyOf(corners);
        materials = SurfacedElement.sorted(materials);
    }

    public static Corridor of(String id, String name, double height, double width, List<Point> axis)
    {
        return new Corridor(id, name, height, width, Space.numbered(axis), axis.size() + 1, null);
    }

    @Override
    public Corridor withCorners(List<Corner> newCorners, int newNextCorner)
    {
        return new Corridor(id, name, height, width, newCorners, newNextCorner, materials);
    }

    @Override
    public Corridor withMaterials(Map<String, String> newMaterials)
    {
        return new Corridor(id, name, height, width, corners, nextCorner, SurfacedElement.sorted(newMaterials));
    }

    @Override
    public List<WallSegment> listWalls()
    {
        int last = corners.size() - 1;
        List<Point> right = listSide(width / 2.0);
        List<Point> left = listSide(-width / 2.0);
        List<WallSegment> walls = new ArrayList<>();
        for ( int i = 0; i < last; i++ ) {
            walls.add(new WallSegment(id, "right-" + corners.get(i).id(), right.get(i), right.get(i + 1), height));
        }
        walls.add(new WallSegment(id, END, right.get(last), left.get(last), height));
        for ( int i = last - 1; i >= 0; i-- ) {
            walls.add(new WallSegment(id, "left-" + corners.get(i).id(), left.get(i + 1), left.get(i), height));
        }
        walls.add(new WallSegment(id, START, left.get(0), right.get(0), height));
        return walls;
    }

    /** @return the axis moved to its right; at a turn, the point where the two sides meet */
    private List<Point> listSide(double distance)
    {
        List<Point> side = new ArrayList<>();
        for ( int i = 0; i < corners.size(); i++ ) {
            Point arrival = directionFrom(Math.max(i - 1, 0));
            Point departure = directionFrom(Math.min(i, corners.size() - 2));
            Point sum = arrival.right().plus(departure.right(), 1.0);
            // The sum has the direction of the corner, and its length is 2 cos(half of the turn)
            double scale = 2.0 * distance / sum.dot(sum);
            side.add(corners.get(i).point().plus(sum, scale).cleaned());
        }
        return side;
    }

    private Point directionFrom(int index)
    {
        return corners.get(index + 1).point().minus(corners.get(index).point()).unit();
    }
}
