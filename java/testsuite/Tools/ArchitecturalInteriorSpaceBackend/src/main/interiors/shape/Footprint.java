package interiors.shape;

import interiors.planar.Point;
import interiors.planar.Polygons;
import java.util.ArrayList;
import java.util.List;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin._PlanarContours;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/**
The floor that a space takes with its walls.

@param outline counterclockwise
@param courtyards clockwise: what the walls of a space leave empty between them
*/
record Footprint(List<Point> outline, List<List<Point>> courtyards)
{
    private static final double TOLERANCE = 1.0e-5;
    /** A corner that turns more than 90 degrees does not end in a point, which could be very far */
    private static final double SHARP_COSINE = -1.0e-6;

    /** @param outline of the inner space, counterclockwise and simple */
    static Footprint around(List<Point> outline, double thickness)
    {
        List<Point> grown = new ArrayList<>();
        for ( int i = 0; i < outline.size(); i++ ) {
            addCorner(grown, previous(outline, i), outline.get(i), next(outline, i), thickness);
        }
        return Polygons.isSimple(grown) && Polygons.signedArea(grown) > 0.0 ?
            new Footprint(List.copyOf(grown), List.of()) : joined(outline, thickness);
    }

    /** @return all its contours, with the solid at the left */
    List<List<Point>> listContours()
    {
        List<List<Point>> contours = new ArrayList<>(List.of(outline));
        contours.addAll(courtyards);
        return contours;
    }

    private static void addCorner(List<Point> grown, Point before, Point corner, Point after, double thickness)
    {
        Point arrival = corner.minus(before).unit();
        Point departure = after.minus(corner).unit();
        if ( arrival.cross(departure) > 0.0 && arrival.dot(departure) < SHARP_COSINE ) {
            // A third side, which is at the same distance from the corner
            double reach = thickness * Math.tan(Math.acos(Math.max(-1.0, arrival.dot(departure))) / 4.0);
            grown.add(corner.plus(arrival.right(), thickness).plus(arrival, reach).cleaned());
            grown.add(corner.plus(departure.right(), thickness).plus(departure, -reach).cleaned());
        }
        else {
            Point sum = arrival.right().plus(departure.right(), 1.0);
            grown.add(corner.plus(sum, 2.0 * thickness / sum.dot(sum)).cleaned());
        }
    }

    /** When two walls of the space are so near that they are one: the union of the space and of each wall */
    private static Footprint joined(List<Point> outline, double thickness)
    {
        ArrayList<ArrayList<Vector2Dd>> union = contourOf(outline);
        for ( int i = 0; i < outline.size(); i++ ) {
            // With its two corners, when they go to the outside
            Point start = outline.get(i);
            Point end = next(outline, i);
            Point direction = end.minus(start).unit();
            List<Point> wall = new ArrayList<>(List.of(end, start));
            List<Point> first = new ArrayList<>();
            List<Point> second = new ArrayList<>();
            addCorner(first, previous(outline, i), start, end, thickness);
            addCorner(second, start, end, next(outline, i + 1), thickness);
            wall.add(isConvex(previous(outline, i), start, end) ? first.get(first.size() - 1) :
                start.plus(direction.right(), thickness));
            wall.add(isConvex(start, end, next(outline, i + 1)) ? second.get(0) :
                end.plus(direction.right(), thickness));
            union = _PlanarContours.unite(union, contourOf(wall), TOLERANCE);
            if ( first.size() == 2 ) {
                union = _PlanarContours.unite(union,
                    contourOf(List.of(start, first.get(0), first.get(1))), TOLERANCE);
            }
        }
        List<Point> outer = null;
        List<List<Point>> courtyards = new ArrayList<>();
        for ( ArrayList<Vector2Dd> contour : union ) {
            List<Point> points = _PlanarContours.straightened(contour, TOLERANCE).stream()
                .map(point -> new Point(point.x(), point.y()).cleaned()).toList();
            if ( Polygons.signedArea(points) > 0.0 ) {
                outer = points;
            }
            else {
                courtyards.add(points);
            }
        }
        return new Footprint(outer, courtyards);
    }

    private static boolean isConvex(Point before, Point corner, Point after)
    {
        return corner.minus(before).cross(after.minus(corner)) > 0.0;
    }

    private static ArrayList<ArrayList<Vector2Dd>> contourOf(List<Point> polygon)
    {
        ArrayList<Vector2Dd> contour = new ArrayList<>();
        polygon.forEach(point -> contour.add(new Vector2Dd(point.x(), point.y())));
        return new ArrayList<>(List.of(contour));
    }

    private static Point previous(List<Point> outline, int index)
    {
        return outline.get((index + outline.size() - 1) % outline.size());
    }

    private static Point next(List<Point> outline, int index)
    {
        return outline.get((index + 1) % outline.size());
    }
}
