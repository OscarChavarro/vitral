//= References:                                                             =
//= [SUTH1974b] Sutherland, Ivan E.; Hodgman, Gary W. "Reentrant Polygon  =
//=          Clipping", Communications of the ACM 17(1), 32-42, 1974.     =
//=          DOI: 10.1145/360767.360802.                                  =

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.convexPolygonClipper;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Clips a convex polygon in space against planes, one after another, with the
algorithm of "Reentrant Polygon Clipping" ([SUTH1974b]): a polygon is the
sequence of its corners, and the same code cuts it by each plane, so any convex
volume is a sequence of calls. It has no limit of corners.

The result of a call is a whole polygon, while the stages of the paper give each
corner to the next one as soon as they have it. `clipToHalfSpace` has a tolerance,
which the paper has not: it is for the programs that divide space many times, as
the cells of a binary space partition and the beams of a beam tracer, where
polygons without area would multiply. `ConvexWindowPolygonClipper` is the same
algorithm for the polygons of the raster, in homogeneous coordinates and with
the attributes of their corners.
Stateless.
*/
public final class ReentrantPolygonClipper
{
    private ReentrantPolygonClipper()
    {
    }

    /**
    The part of a convex polygon in the half-space `normal . p <= distance`
    @param normal a unit vector
    @param tolerance a positive length: a corner nearer than it to the plane is
    on the plane, corners nearer than it to each other are one, and a polygon
    thinner than it has no corners
    */
    public static ArrayList<Vector3Dd> clipToHalfSpace(ArrayList<Vector3Dd> polygon, Vector3Dd normal,
        double distance, double tolerance)
    {
        final ArrayList<Vector3Dd> kept = new ArrayList<>(polygon.size() + 1);
        for ( int i = 0; i < polygon.size(); i++ ) {
            final Vector3Dd corner = polygon.get(i);
            final Vector3Dd next = polygon.get((i + 1) % polygon.size());
            final double height = corner.dotProduct(normal) - distance;
            final double nextHeight = next.dotProduct(normal) - distance;
            final boolean isInside = height <= tolerance;
            if ( isInside ) {
                kept.add(corner);
            }
            // An edge that ends on the plane has its corner already
            if ( isInside != (nextHeight <= tolerance) && Math.min(height, nextHeight) < -tolerance ) {
                kept.add(corner.add(next.subtract(corner).multiply(height/(height - nextHeight))));
            }
        }
        final ArrayList<Vector3Dd> corners = new ArrayList<>(kept.size());
        for ( int i = 0; i < kept.size(); i++ ) {
            if ( kept.get(i).distance(kept.get((i + 1) % kept.size())) > tolerance ) {
                corners.add(kept.get(i));
            }
        }
        if ( corners.size() < 3 || isThin(corners, tolerance) ) {
            corners.clear();
        }
        return corners;
    }

    private static boolean isThin(ArrayList<Vector3Dd> polygon, double tolerance)
    {
        Vector3Dd doubleArea = new Vector3Dd();
        double longest = 0;
        for ( int i = 0; i < polygon.size(); i++ ) {
            final Vector3Dd corner = polygon.get(i).subtract(polygon.get(0));
            final Vector3Dd next = polygon.get((i + 1) % polygon.size()).subtract(polygon.get(0));
            doubleArea = doubleArea.add(corner.crossProduct(next));
            longest = Math.max(longest, corner.distance(next));
        }
        return doubleArea.length() <= 2*tolerance*longest;
    }

    /**
    Keeps the part of the convex polygon where n . p + c >= minimumDistance. It
    has no tolerance, and gives also polygons without area
    */
    /// BORROW: `clippedRef`: valid during the call.
    public static void clipByPlane(
        ArrayList<Vector3Dd> polygon,
        Vector3Dd normal,
        double constant,
        double minimumDistance,
        ArrayList<Vector3Dd> clippedRef) {
        clippedRef.clear();
        final int n = polygon.size();
        for ( int i = 0; i < n; i++ ) {
            final Vector3Dd s = polygon.get(i);
            final Vector3Dd t = polygon.get((i + 1) % n);
            final double fs = normal.dotProduct(s) + constant - minimumDistance;
            final double ft = normal.dotProduct(t) + constant - minimumDistance;
            if ( fs >= 0.0 ) {
                clippedRef.add(s);
            }
            if ( (fs >= 0.0) != (ft >= 0.0) ) {
                final double u = fs / (fs - ft);
                clippedRef.add(s.add(t.subtract(s).multiply(u)));
            }
        }
    }
}
