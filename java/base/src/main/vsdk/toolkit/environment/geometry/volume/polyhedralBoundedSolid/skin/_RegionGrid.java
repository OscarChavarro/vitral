package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin;

import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulation;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunay.DelaunayTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement.RefinedTriangulator;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/**
The lines that divide a region. When it has only right angles they go in two
directions, and cross the whole region; if not, there are only points in its
border.
*/
public final class _RegionGrid
{
    private final double tolerance;
    /// In the directions of the lines, when there are only right angles
    /// OWN: the lists belong to this object; released with it.
    private final ArrayList<ArrayList<Vector2Dd>> contours;
    /// The first direction of the lines, or null when there are other angles
    private final Vector2Dd axis;
    /// Sorted: the lines of constant first coordinate, and the ones of the second
    /// OWN: the lists belong to this object; released with it.
    private final ArrayList<ArrayList<Double>> lines;
    private final double[] bounds;

    /**
    @param ends receives the points where its lines meet its border
    */
    /// BORROW: `region`, `ends`: valid during the call.
    public _RegionGrid(ArrayList<ArrayList<Vector2Dd>> region, double tolerance, ArrayList<Vector2Dd> ends)
    {
        this.tolerance = tolerance;
        axis = findAxis(region, tolerance);
        lines = new ArrayList<ArrayList<Double>>();
        lines.add(new ArrayList<Double>());
        lines.add(new ArrayList<Double>());
        contours = new ArrayList<ArrayList<Vector2Dd>>();
        for ( int i = 0; i < region.size(); i++ ) {
            ArrayList<Vector2Dd> contour = new ArrayList<Vector2Dd>();
            for ( int j = 0; j < region.get(i).size(); j++ ) {
                contour.add(axis == null ? region.get(i).get(j) : turned(region.get(i).get(j)));
            }
            contours.add(contour);
        }
        bounds = _PlanarContours.boundsOf(contours);
        for ( int i = 0; i < region.size(); i++ ) {
            for ( int j = 0; j < region.get(i).size(); j++ ) {
                if ( axis == null ) {
                    ends.add(region.get(i).get(j));
                }
                else {
                    addLine(0, contours.get(i).get(j).x(), ends);
                    addLine(1, contours.get(i).get(j).y(), ends);
                }
            }
        }
    }

    /**
    Makes a corner in a point, when it is in the border of the region.

    @param ends receives the points where the new lines meet the border
    */
    /// BORROW: `ends`: valid during the call.
    public void addBorderPoint(Vector2Dd point, ArrayList<Vector2Dd> ends)
    {
        Vector2Dd place = axis == null ? point : turned(point);
        if ( place.x() < bounds[0] - tolerance || place.x() > bounds[2] + tolerance ||
             place.y() < bounds[1] - tolerance || place.y() > bounds[3] + tolerance ) {
            return;
        }
        for ( int i = 0; i < contours.size(); i++ ) {
            ArrayList<Vector2Dd> contour = contours.get(i);
            for ( int j = 0; j < contour.size(); j++ ) {
                Vector2Dd start = contour.get(j);
                Vector2Dd end = _PlanarContours.next(contour, j);
                if ( _PlanarContours.distanceToSegment(place, start, end) > tolerance ||
                     Vector2Dd.distance(place, start) <= tolerance || Vector2Dd.distance(place, end) <= tolerance ) {
                    continue;
                }
                if ( axis == null ) {
                    contour.add(j + 1, place);
                    return;
                }
                if ( Math.abs(end.x() - start.x()) > Math.abs(end.y() - start.y()) ) {
                    addLine(0, place.x(), ends);
                }
                else {
                    addLine(1, place.y(), ends);
                }
            }
        }
    }

    /**
    @param largestSize 0 for any
    @param largestProportion 0 for any
    @param smallestSize length of the parts that the proportion can ask for
    @return rectangles or triangles, counterclockwise
    */
    /// OWN (return): new object; the caller holds it.
    public ArrayList<ArrayList<Vector2Dd>> divide(double largestSize, double largestProportion, double smallestSize)
    {
        if ( axis == null ) {
            return triangulate(largestSize);
        }
        ArrayList<Double> first = divideIntervals(lines.get(0), largestSize);
        ArrayList<Double> second = divideIntervals(lines.get(1), largestSize);
        if ( largestProportion > 0.0 ) {
            double firstLimit = Math.max(smallestSize, largestProportion * smallestInterval(second));
            second = divideIntervals(second, Math.max(smallestSize, largestProportion * smallestInterval(first)));
            first = divideIntervals(first, firstLimit);
        }

        ArrayList<ArrayList<Vector2Dd>> rectangles = new ArrayList<ArrayList<Vector2Dd>>();
        for ( int i = 1; i < first.size(); i++ ) {
            for ( int j = 1; j < second.size(); j++ ) {
                double left = first.get(i - 1);
                double right = first.get(i);
                double bottom = second.get(j - 1);
                double top = second.get(j);
                if ( _PlanarContours.contains(
                         contours, new Vector2Dd((left + right) / 2.0, (bottom + top) / 2.0)) ) {
                    ArrayList<Vector2Dd> rectangle = new ArrayList<Vector2Dd>();
                    rectangle.add(returned(left, bottom));
                    rectangle.add(returned(right, bottom));
                    rectangle.add(returned(right, top));
                    rectangle.add(returned(left, top));
                    rectangles.add(rectangle);
                }
            }
        }
        return rectangles;
    }

    private ArrayList<ArrayList<Vector2Dd>> triangulate(double largestSize)
    {
        Polygon2D polygon = _PlanarContours.toPolygon(contours);
        PolygonTriangulator triangulator =
            largestSize > 0.0 ? new RefinedTriangulator(largestSize) : new DelaunayTriangulator();
        PolygonTriangulation mesh = triangulator.triangulate(polygon);
        ArrayList<ArrayList<Vector2Dd>> triangles = new ArrayList<ArrayList<Vector2Dd>>();
        for ( int i = 0; i < mesh.getTriangleCount(); i++ ) {
            ArrayList<Vector2Dd> triangle = new ArrayList<Vector2Dd>();
            for ( int j = 0; j < 3; j++ ) {
                triangle.add(mesh.getTriangleVertex(i, j));
            }
            triangles.add(triangle);
        }
        return triangles;
    }

    /// BORROW: `region`: valid during the call.
    private static Vector2Dd findAxis(ArrayList<ArrayList<Vector2Dd>> region, double tolerance)
    {
        Vector2Dd longest = new Vector2Dd();
        for ( int i = 0; i < region.size(); i++ ) {
            for ( int j = 0; j < region.get(i).size(); j++ ) {
                Vector2Dd side = _PlanarContours.next(region.get(i), j).subtract(region.get(i).get(j));
                if ( side.length() > longest.length() ) {
                    longest = side;
                }
            }
        }
        Vector2Dd direction = longest.multiply(1.0 / longest.length());
        // In the first quarter, so that turned regions of one face agree
        for ( int i = 0; i < 3 && (direction.x() <= 0.0 || direction.y() < 0.0); i++ ) {
            direction = new Vector2Dd(-direction.y(), direction.x());
        }
        for ( int i = 0; i < region.size(); i++ ) {
            for ( int j = 0; j < region.get(i).size(); j++ ) {
                Vector2Dd side = _PlanarContours.next(region.get(i), j).subtract(region.get(i).get(j));
                if ( Math.abs(_PlanarContours.cross(direction, side)) > tolerance &&
                     Math.abs(_PlanarContours.dot(direction, side)) > tolerance ) {
                    return null;
                }
            }
        }
        return direction;
    }

    /// BORROW: `ends`: valid during the call.
    private void addLine(int direction, double value, ArrayList<Vector2Dd> ends)
    {
        ArrayList<Double> values = lines.get(direction);
        int place = 0;
        while ( place < values.size() && values.get(place) < value - tolerance ) {
            place++;
        }
        if ( place < values.size() && values.get(place) <= value + tolerance ) {
            return;
        }
        values.add(place, value);
        for ( int i = 0; i < contours.size(); i++ ) {
            for ( int j = 0; j < contours.get(i).size(); j++ ) {
                Vector2Dd start = contours.get(i).get(j);
                Vector2Dd end = _PlanarContours.next(contours.get(i), j);
                double from = direction == 0 ? start.x() : start.y();
                double to = direction == 0 ? end.x() : end.y();
                if ( Math.abs(to - from) > tolerance &&
                     value > Math.min(from, to) - tolerance && value < Math.max(from, to) + tolerance ) {
                    ends.add(direction == 0 ? returned(value, start.y()) : returned(start.x(), value));
                }
            }
        }
    }

    /// BORROW: `values`: valid during the call.
    private static ArrayList<Double> divideIntervals(ArrayList<Double> values, double limit)
    {
        ArrayList<Double> result = new ArrayList<Double>();
        result.add(values.get(0));
        for ( int i = 1; i < values.size(); i++ ) {
            double length = values.get(i) - values.get(i - 1);
            int count = limit > 0.0 ? Math.max(1, (int)Math.ceil(length / limit - 1.0e-6)) : 1;
            for ( int j = 1; j < count; j++ ) {
                result.add(values.get(i - 1) + length * j / count);
            }
            result.add(values.get(i));
        }
        return result;
    }

    /// BORROW: `values`: valid during the call.
    private static double smallestInterval(ArrayList<Double> values)
    {
        double smallest = Double.MAX_VALUE;
        for ( int i = 1; i < values.size(); i++ ) {
            smallest = Math.min(smallest, values.get(i) - values.get(i - 1));
        }
        return smallest;
    }

    private Vector2Dd turned(Vector2Dd point)
    {
        return new Vector2Dd(_PlanarContours.dot(axis, point), _PlanarContours.cross(axis, point));
    }

    private Vector2Dd returned(double first, double second)
    {
        return new Vector2Dd(axis.x() * first - axis.y() * second, axis.y() * first + axis.x() * second);
    }
}
