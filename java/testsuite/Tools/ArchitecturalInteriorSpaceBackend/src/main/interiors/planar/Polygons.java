package interiors.planar;

import java.util.ArrayList;
import java.util.List;

/** Measures of simple polygons and segments of the floor */
public final class Polygons
{
    private Polygons()
    {
    }

    /** @return the area, positive when the polygon is counterclockwise */
    public static double signedArea(List<Point> polygon)
    {
        double sum = 0.0;
        for ( int i = 0; i < polygon.size(); i++ ) {
            sum += polygon.get(i).cross(next(polygon, i));
        }
        return sum / 2.0;
    }

    /** @return whether only the neighbor sides touch, and only in their common corner */
    public static boolean isSimple(List<Point> polygon)
    {
        int size = polygon.size();
        if ( size < 3 ) {
            return false;
        }
        for ( int i = 0; i < size; i++ ) {
            Point start = polygon.get(i);
            Point end = next(polygon, i);
            if ( start.distanceTo(end) < Grid.TOLERANCE || turnsBack(start, end, next(polygon, i + 1)) ) {
                return false;
            }
            for ( int j = i + 2; j < size; j++ ) {
                boolean areNeighbors = i == 0 && j == size - 1;
                if ( !areNeighbors &&
                     segmentDistance(start, end, polygon.get(j), next(polygon, j)) < Grid.TOLERANCE ) {
                    return false;
                }
            }
        }
        return true;
    }

    /** @return whether the point is in the polygon or in its border */
    public static boolean contains(List<Point> polygon, Point point)
    {
        boolean isInside = false;
        for ( int i = 0; i < polygon.size(); i++ ) {
            Point start = polygon.get(i);
            Point end = next(polygon, i);
            if ( pointDistance(point, start, end) < Grid.TOLERANCE ) {
                return true;
            }
            if ( start.y() > point.y() != end.y() > point.y() &&
                 point.x() < start.x() +
                     (end.x() - start.x()) * (point.y() - start.y()) / (end.y() - start.y()) ) {
                isInside = !isInside;
            }
        }
        return isInside;
    }

    /** @return whether the whole segment is in the polygon or in its border */
    public static boolean containsSegment(List<Point> polygon, Point start, Point end)
    {
        Point direction = end.minus(start);
        List<Double> cuts = new ArrayList<>(List.of(0.0, 1.0));
        for ( int i = 0; i < polygon.size(); i++ ) {
            Point corner = polygon.get(i);
            Point side = next(polygon, i).minus(corner);
            double determinant = direction.cross(side);
            if ( Math.abs(determinant) > Grid.TOLERANCE * Grid.TOLERANCE ) {
                double cut = corner.minus(start).cross(side) / determinant;
                if ( cut > 0.0 && cut < 1.0 ) {
                    cuts.add(cut);
                }
            }
        }
        cuts.sort(null);
        for ( int i = 1; i < cuts.size(); i++ ) {
            if ( !contains(polygon, start.plus(direction, (cuts.get(i - 1) + cuts.get(i)) / 2.0)) ) {
                return false;
            }
        }
        return contains(polygon, start) && contains(polygon, end);
    }

    /** @return the distance between two polygons, which is zero when they have a point in common */
    public static double distance(List<Point> first, List<Point> second)
    {
        if ( contains(first, second.get(0)) || contains(second, first.get(0)) ) {
            return 0.0;
        }
        double nearest = Double.POSITIVE_INFINITY;
        for ( int i = 0; i < first.size(); i++ ) {
            for ( int j = 0; j < second.size(); j++ ) {
                nearest = Math.min(nearest,
                    segmentDistance(first.get(i), next(first, i), second.get(j), next(second, j)));
            }
        }
        return nearest;
    }

    /**
    A quick answer, from the boxes of the two polygons.

    @return false when they can be nearer than the given distance
    */
    public static boolean areFarther(List<Point> first, List<Point> second, double distance)
    {
        double[] box1 = boxOf(first);
        double[] box2 = boxOf(second);
        return box1[0] > box2[2] + distance || box2[0] > box1[2] + distance ||
            box1[1] > box2[3] + distance || box2[1] > box1[3] + distance;
    }

    /** @return the smallest x and y, and the largest ones */
    private static double[] boxOf(List<Point> polygon)
    {
        double[] box = {Double.POSITIVE_INFINITY, Double.POSITIVE_INFINITY,
            Double.NEGATIVE_INFINITY, Double.NEGATIVE_INFINITY};
        for ( Point point : polygon ) {
            box[0] = Math.min(box[0], point.x());
            box[1] = Math.min(box[1], point.y());
            box[2] = Math.max(box[2], point.x());
            box[3] = Math.max(box[3], point.y());
        }
        return box;
    }

    private static double segmentDistance(Point start1, Point end1, Point start2, Point end2)
    {
        if ( areCrossed(start1, end1, start2, end2) ) {
            return 0.0;
        }
        return Math.min(
            Math.min(pointDistance(start1, start2, end2), pointDistance(end1, start2, end2)),
            Math.min(pointDistance(start2, start1, end1), pointDistance(end2, start1, end1)));
    }

    private static boolean areCrossed(Point start1, Point end1, Point start2, Point end2)
    {
        Point direction1 = end1.minus(start1);
        Point direction2 = end2.minus(start2);
        return direction1.cross(start2.minus(start1)) * direction1.cross(end2.minus(start1)) < 0.0 &&
            direction2.cross(start1.minus(start2)) * direction2.cross(end1.minus(start2)) < 0.0;
    }

    private static double pointDistance(Point point, Point start, Point end)
    {
        Point direction = end.minus(start);
        double squaredLength = direction.dot(direction);
        double position = squaredLength == 0.0 ? 0.0 :
            Math.max(0.0, Math.min(1.0, point.minus(start).dot(direction) / squaredLength));
        return point.distanceTo(start.plus(direction, position));
    }

    /** @return whether the second side goes over the first one */
    private static boolean turnsBack(Point start, Point corner, Point end)
    {
        Point arrival = corner.minus(start);
        Point departure = end.minus(corner);
        return arrival.dot(departure) < 0.0 &&
            Math.abs(arrival.cross(departure)) < Grid.TOLERANCE * arrival.length();
    }

    private static Point next(List<Point> polygon, int index)
    {
        return polygon.get((index + 1) % polygon.size());
    }
}
