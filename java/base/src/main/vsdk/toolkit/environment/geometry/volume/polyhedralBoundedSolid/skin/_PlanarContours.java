package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin;

import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.genericPolygonClipper.WeilerAthertonPolygonClipper;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.geometry.surface.polygon._Polygon2DContour;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/**
Operations over sets of closed contours of a plane. The inside is at the left
of each contour: the outer ones are counterclockwise, and the holes clockwise.
*/
public final class _PlanarContours
{
    private static final double MINIMUM_CONTACT_FRACTION = 1.0e-9;
    /// How far from a contour its inside is looked for, in tolerances
    private static final double PROBE_STEPS = 4.0;

    private _PlanarContours()
    {
    }

    public static double cross(Vector2Dd first, Vector2Dd second)
    {
        return first.x() * second.y() - first.y() * second.x();
    }

    public static double dot(Vector2Dd first, Vector2Dd second)
    {
        return first.x() * second.x() + first.y() * second.y();
    }

    public static Vector2Dd direction(Vector2Dd from, Vector2Dd to)
    {
        Vector2Dd offset = to.subtract(from);
        return offset.multiply(1.0 / offset.length());
    }

    /// BORROW: `contour`: valid during the call.
    public static Vector2Dd next(ArrayList<Vector2Dd> contour, int index)
    {
        return contour.get((index + 1) % contour.size());
    }

    /// BORROW: `contour`: valid during the call.
    public static Vector2Dd previous(ArrayList<Vector2Dd> contour, int index)
    {
        return contour.get((index + contour.size() - 1) % contour.size());
    }

    /**
    @return the area, negative for a hole
    */
    /// BORROW: `contour`: valid during the call.
    public static double signedArea(ArrayList<Vector2Dd> contour)
    {
        double sum = 0.0;
        for ( int i = 2; i < contour.size(); i++ ) {
            sum += cross(contour.get(i - 1).subtract(contour.get(0)), contour.get(i).subtract(contour.get(0)));
        }
        return sum / 2.0;
    }

    /// BORROW: `contours`: valid during the call.
    public static double areaOf(ArrayList<ArrayList<Vector2Dd>> contours)
    {
        double sum = 0.0;
        for ( int i = 0; i < contours.size(); i++ ) {
            sum += signedArea(contours.get(i));
        }
        return sum;
    }

    public static double distanceToSegment(Vector2Dd point, Vector2Dd start, Vector2Dd end)
    {
        Vector2Dd side = end.subtract(start);
        double squaredLength = side.lengthSquared();
        double position = squaredLength == 0.0 ? 0.0 :
            Math.max(0.0, Math.min(1.0, dot(point.subtract(start), side) / squaredLength));
        return Vector2Dd.distance(point, start.add(side.multiply(position)));
    }

    /**
    @return whether the point is inside of an odd number of contours. In a
    border the answer can be any
    */
    /// BORROW: `contours`: valid during the call.
    public static boolean contains(ArrayList<ArrayList<Vector2Dd>> contours, Vector2Dd point)
    {
        boolean isInside = false;
        for ( int i = 0; i < contours.size(); i++ ) {
            if ( isInsideContour(contours.get(i), point) ) {
                isInside = !isInside;
            }
        }
        return isInside;
    }

    /// BORROW: `contour`: valid during the call.
    private static boolean isInsideContour(ArrayList<Vector2Dd> contour, Vector2Dd point)
    {
        boolean isInside = false;
        for ( int i = 0; i < contour.size(); i++ ) {
            Vector2Dd start = contour.get(i);
            Vector2Dd end = next(contour, i);
            if ( start.y() > point.y() != end.y() > point.y() &&
                 point.x() < start.x() +
                     (end.x() - start.x()) * (point.y() - start.y()) / (end.y() - start.y()) ) {
                isInside = !isInside;
            }
        }
        return isInside;
    }

    /// BORROW: `contours`: valid during the call.
    public static boolean isInBorder(ArrayList<ArrayList<Vector2Dd>> contours, Vector2Dd point, double tolerance)
    {
        for ( int i = 0; i < contours.size(); i++ ) {
            for ( int j = 0; j < contours.get(i).size(); j++ ) {
                if ( distanceToSegment(point, contours.get(i).get(j), next(contours.get(i), j)) <= tolerance ) {
                    return true;
                }
            }
        }
        return false;
    }

    /**
    @return the smallest coordinates of the contours and then the largest ones
    */
    /// BORROW: `contours`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static double[] boundsOf(ArrayList<ArrayList<Vector2Dd>> contours)
    {
        double[] bounds = {Double.MAX_VALUE, Double.MAX_VALUE, -Double.MAX_VALUE, -Double.MAX_VALUE};
        for ( int i = 0; i < contours.size(); i++ ) {
            for ( int j = 0; j < contours.get(i).size(); j++ ) {
                Vector2Dd point = contours.get(i).get(j);
                bounds[0] = Math.min(bounds[0], point.x());
                bounds[1] = Math.min(bounds[1], point.y());
                bounds[2] = Math.max(bounds[2], point.x());
                bounds[3] = Math.max(bounds[3], point.y());
            }
        }
        return bounds;
    }

    /// BORROW: `first`, `second`: valid during the call.
    public static boolean areApart(double[] first, double[] second, double tolerance)
    {
        return first[0] > second[2] + tolerance || second[0] > first[2] + tolerance ||
            first[1] > second[3] + tolerance || second[1] > first[3] + tolerance;
    }

    /**
    Divides the contours of `subject` by the ones of `clip`.

    @param inner receives the points that are in both
    @param outer receives the points that are only in the subject
    */
    /// BORROW: `clip`, `subject`, `inner`, `outer`: valid during the call.
    public static void divide(ArrayList<ArrayList<Vector2Dd>> clip, ArrayList<ArrayList<Vector2Dd>> subject,
        double tolerance, ArrayList<ArrayList<Vector2Dd>> inner, ArrayList<ArrayList<Vector2Dd>> outer)
    {
        Polygon2D innerPolygon = new Polygon2D();
        Polygon2D outerPolygon = new Polygon2D();
        WeilerAthertonPolygonClipper clipper = newClipper(clip, subject, tolerance);
        clipper.clipPolygons(toPolygon(clip), toPolygon(subject), innerPolygon, outerPolygon);
        if ( clipper.isLastClipAbandoned() ) {
            throw new ArithmeticException("A face cannot be divided by a claim");
        }
        addContours(innerPolygon, tolerance, inner);
        addContours(outerPolygon, tolerance, outer);
    }

    /// BORROW: `first`, `second`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static ArrayList<ArrayList<Vector2Dd>> unite(ArrayList<ArrayList<Vector2Dd>> first,
        ArrayList<ArrayList<Vector2Dd>> second, double tolerance)
    {
        ArrayList<ArrayList<Vector2Dd>> result = new ArrayList<ArrayList<Vector2Dd>>();
        Polygon2D polygon = new Polygon2D();
        WeilerAthertonPolygonClipper clipper = newClipper(first, second, tolerance);
        clipper.unionPolygons(toPolygon(first), toPolygon(second), polygon);
        if ( clipper.isLastClipAbandoned() ) {
            throw new ArithmeticException("Two regions of a face cannot be joined");
        }
        addContours(polygon, tolerance, result);
        return result;
    }

    /**
    @return each connected part, with its outline first and then its holes
    */
    /// BORROW: `contours`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static ArrayList<ArrayList<ArrayList<Vector2Dd>>> separate(
        ArrayList<ArrayList<Vector2Dd>> contours, double tolerance)
    {
        ArrayList<ArrayList<ArrayList<Vector2Dd>>> parts = new ArrayList<ArrayList<ArrayList<Vector2Dd>>>();
        for ( int i = 0; i < contours.size(); i++ ) {
            if ( signedArea(contours.get(i)) > 0.0 ) {
                ArrayList<ArrayList<Vector2Dd>> part = new ArrayList<ArrayList<Vector2Dd>>();
                part.add(contours.get(i));
                parts.add(part);
            }
        }
        for ( int i = 0; i < contours.size(); i++ ) {
            if ( signedArea(contours.get(i)) <= 0.0 ) {
                int owner = findOwner(parts, contours.get(i), tolerance);
                if ( owner < 0 ) {
                    throw new ArithmeticException("A hole is out of every outline");
                }
                parts.get(owner).add(contours.get(i));
            }
        }
        return parts;
    }

    /**
    @return the smallest outline around a hole, or -1
    */
    /// BORROW: `parts`, `hole`: valid during the call.
    private static int findOwner(ArrayList<ArrayList<ArrayList<Vector2Dd>>> parts, ArrayList<Vector2Dd> hole,
        double tolerance)
    {
        Vector2Dd probe = pointAtLeft(hole, tolerance);
        int owner = -1;
        for ( int i = 0; i < parts.size(); i++ ) {
            ArrayList<Vector2Dd> outline = parts.get(i).get(0);
            if ( isInsideContour(outline, probe) &&
                 (owner < 0 || signedArea(outline) < signedArea(parts.get(owner).get(0))) ) {
                owner = i;
            }
        }
        return owner;
    }

    /**
    @return the contour without the corners where it goes straight
    */
    /// BORROW: `contour`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static ArrayList<Vector2Dd> straightened(ArrayList<Vector2Dd> contour, double tolerance)
    {
        ArrayList<Vector2Dd> result = new ArrayList<Vector2Dd>(contour);
        int i = 0;
        while ( i < result.size() && result.size() > 3 ) {
            if ( distanceToSegment(result.get(i), previous(result, i), next(result, i)) <= tolerance ) {
                result.remove(i);
                i = Math.max(i - 1, 0);
            }
            else {
                i++;
            }
        }
        return result;
    }

    /// OWN (return): new object; the caller holds it.
    /// BORROW: `contours`: valid during the call.
    public static Polygon2D toPolygon(ArrayList<ArrayList<Vector2Dd>> contours)
    {
        Polygon2D polygon = new Polygon2D();
        for ( int i = 0; i < contours.size(); i++ ) {
            if ( i > 0 ) {
                polygon.nextLoop();
            }
            for ( int j = 0; j < contours.get(i).size(); j++ ) {
                polygon.addVertex(contours.get(i).get(j).x(), contours.get(i).get(j).y());
            }
        }
        return polygon;
    }

    /**
    @return a point near the longest side of the contour, at its left
    */
    /// BORROW: `contour`: valid during the call.
    private static Vector2Dd pointAtLeft(ArrayList<Vector2Dd> contour, double tolerance)
    {
        int longest = 0;
        double length = 0.0;
        for ( int i = 0; i < contour.size(); i++ ) {
            double each = Vector2Dd.distance(contour.get(i), next(contour, i));
            if ( each > length ) {
                length = each;
                longest = i;
            }
        }
        Vector2Dd along = direction(contour.get(longest), next(contour, longest));
        Vector2Dd middle = contour.get(longest).add(next(contour, longest)).multiply(0.5);
        return middle.add(new Vector2Dd(-along.y(), along.x()).multiply(PROBE_STEPS * tolerance));
    }

    /// Without the contours that are only a line
    /// BORROW: `polygon`, `result`: valid during the call.
    private static void addContours(Polygon2D polygon, double tolerance, ArrayList<ArrayList<Vector2Dd>> result)
    {
        for ( int i = 0; i < polygon.getLoops().size(); i++ ) {
            /// BORROW: element of a list; valid in this method.
            _Polygon2DContour loopRef = polygon.getLoops().get(i);
            ArrayList<Vector2Dd> contour = new ArrayList<Vector2Dd>();
            double perimeter = 0.0;
            for ( int j = 0; j < loopRef.getVertices().size(); j++ ) {
                contour.add(new Vector2Dd(loopRef.getVertices().get(j).getX(), loopRef.getVertices().get(j).getY()));
            }
            for ( int j = 0; j < contour.size(); j++ ) {
                perimeter += Vector2Dd.distance(contour.get(j), next(contour, j));
            }
            if ( Math.abs(signedArea(contour)) > tolerance * perimeter ) {
                result.add(contour);
            }
        }
    }

    /// BORROW: `first`, `second`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    private static WeilerAthertonPolygonClipper newClipper(ArrayList<ArrayList<Vector2Dd>> first,
        ArrayList<ArrayList<Vector2Dd>> second, double tolerance)
    {
        double[] box1 = boundsOf(first);
        double[] box2 = boundsOf(second);
        double width = Math.max(box1[2], box2[2]) - Math.min(box1[0], box2[0]);
        double height = Math.max(box1[3], box2[3]) - Math.min(box1[1], box2[1]);
        double fraction = tolerance / Math.sqrt(width * width + height * height);
        return new WeilerAthertonPolygonClipper(Math.max(MINIMUM_CONTACT_FRACTION, Math.min(0.5, fraction)));
    }
}
