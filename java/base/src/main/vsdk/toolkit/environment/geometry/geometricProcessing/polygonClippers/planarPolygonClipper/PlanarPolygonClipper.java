package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.planarPolygonClipper;

import java.util.ArrayList;
import java.util.List;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

/**
The 2D clips that do not need the Weiler-Atherton clipper: polygons against a
line, segments and convex polygons against a convex polygon, segments against a
general polygon (with holes, even-odd rule), and conversions to and from
Polygon2D. The discontinuity location, the hidden surface removal and the
leaves of the Doom maps use them. Convex polygons are counter clockwise.
Stateless.

Java adaptation: the C++ out-parameters a and b of clipSegmentToConvex are
modified in place (Vector2Dd.set), so callers pass their own copies.
*/
public final class PlanarPolygonClipper {
    private static final int MAXIMUM_CUTS = 512;

    private PlanarPolygonClipper() {
    }

    private static double cross(Vector2Dd a, Vector2Dd b) {
        return a.x() * b.y() - a.y() * b.x();
    }

    private static double distanceToSegment(Vector2Dd p, Vector2Dd a, Vector2Dd b) {
        final Vector2Dd ab = b.subtract(a);
        final double lengthSquared = ab.lengthSquared();
        double t = 0.0;
        if ( lengthSquared > 0.0 ) {
            final Vector2Dd ap = p.subtract(a);
            t = (ap.x() * ab.x() + ap.y() * ab.y()) / lengthSquared;
            t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
        }
        return p.subtract(a.add(ab.multiply(t))).length();
    }

    /** Twice the signed area: positive for a counter clockwise polygon */
    public static double doubleSignedArea(List<Vector2Dd> polygon) {
        double area = 0.0;
        final int n = polygon.size();
        for ( int i = 0; i < n; i++ ) {
            area += cross(polygon.get(i), polygon.get((i + 1) % n));
        }
        return area;
    }

    /** Reverses the polygon when it is clockwise */
    /// BORROW: `polygonRef`: valid during the call.
    public static void makeCounterClockwise(ArrayList<Vector2Dd> polygonRef) {
        if ( doubleSignedArea(polygonRef) >= 0.0 ) {
            return;
        }
        final int n = polygonRef.size();
        for ( int i = 0; i < n / 2; i++ ) {
            final Vector2Dd t = polygonRef.get(i);
            polygonRef.set(i, polygonRef.get(n - 1 - i));
            polygonRef.set(n - 1 - i, t);
        }
    }

    /**
    Clips the segment ab to the convex polygon (Cyrus-Beck). Returns false
    when nothing of it is left
    */
    /// BORROW: `aRef`, `bRef`: valid during the call.
    public static boolean clipSegmentToConvex(
        ArrayList<Vector2Dd> convex,
        Vector2Dd aRef,
        Vector2Dd bRef,
        double tolerance) {
        double tIn = 0.0;
        double tOut = 1.0;
        final Vector2Dd d = bRef.subtract(aRef);
        final int n = convex.size();
        for ( int i = 0; i < n; i++ ) {
            final Vector2Dd p = convex.get(i);
            final Vector2Dd edge = convex.get((i + 1) % n).subtract(p);
            final double edgeLength = edge.length();
            if ( edgeLength <= 0.0 ) {
                continue;
            }
            // Inside is on the left: cross(edge, x - p) >= -tolerance * |edge|
            final double f0 = cross(edge, aRef.subtract(p)) + tolerance * edgeLength;
            final double df = cross(edge, d);
            if ( df == 0.0 ) {
                if ( f0 < 0.0 ) {
                    return false;
                }
                continue;
            }
            final double t = -f0 / df;
            if ( df > 0.0 ) {
                if ( t > tIn ) {
                    tIn = t;
                }
            }
            else if ( t < tOut ) {
                tOut = t;
            }
            if ( tIn > tOut ) {
                return false;
            }
        }
        final Vector2Dd start = aRef.add(d.multiply(tIn));
        final Vector2Dd end = aRef.add(d.multiply(tOut));
        aRef.set(start);
        bRef.set(end);
        return true;
    }

    /** Sutherland-Hodgman clip of a polygon by a convex polygon */
    /// BORROW: `clippedRef`: valid during the call.
    public static void clipToConvex(
        List<Vector2Dd> subject,
        List<Vector2Dd> convex,
        ArrayList<Vector2Dd> clippedRef) {
        ArrayList<Vector2Dd> current = new ArrayList<>(subject);
        final int n = convex.size();
        for ( int e = 0; e < n && current.size() > 0; e++ ) {
            final Vector2Dd p = convex.get(e);
            final Vector2Dd edge = convex.get((e + 1) % n).subtract(p);
            final ArrayList<Vector2Dd> next = new ArrayList<>();
            final int m = current.size();
            for ( int i = 0; i < m; i++ ) {
                final Vector2Dd s = current.get(i);
                final Vector2Dd t = current.get((i + 1) % m);
                final double fs = cross(edge, s.subtract(p));
                final double ft = cross(edge, t.subtract(p));
                if ( fs >= 0.0 ) {
                    next.add(s);
                }
                if ( (fs >= 0.0) != (ft >= 0.0) ) {
                    final double u = fs / (fs - ft);
                    next.add(s.add(t.subtract(s).multiply(u)));
                }
            }
            current = next;
        }
        clippedRef.clear();
        clippedRef.addAll(current);
    }

    /**
    The part of a convex polygon on the right side of a line, or on it. Without
    corners if it has less than three
    @param tolerance the distance to the line under which a corner is on it
    */
    public static ArrayList<Vector2Dd> clipToRightSide(
        ArrayList<Vector2Dd> polygon,
        Vector2Dd origin,
        Vector2Dd direction,
        double tolerance) {
        ArrayList<Vector2Dd> result = new ArrayList<Vector2Dd>();
        final double length = direction.length();
        if ( length == 0.0 || polygon.size() < 3 ) {
            return polygon;
        }
        // The signed distance of each vertex to the line: positive on the left side
        ArrayList<Double> distances = new ArrayList<Double>();
        for ( int i = 0; i < polygon.size(); i++ ) {
            final Vector2Dd relative = polygon.get(i).subtract(origin);
            final double distance = (direction.x() * relative.y() - direction.y() * relative.x()) / length;
            distances.add(Math.abs(distance) < tolerance ? 0.0 : distance);
        }
        for ( int i = 0; i < polygon.size(); i++ ) {
            final int next = (i + 1) % polygon.size();
            final double here = distances.get(i);
            final double there = distances.get(next);
            if ( here <= 0.0 ) {
                result.add(polygon.get(i));
            }
            if ( (here < 0.0 && there > 0.0) || (here > 0.0 && there < 0.0) ) {
                final double t = here / (here - there);
                result.add(polygon.get(i).add(polygon.get(next).subtract(polygon.get(i)).multiply(t)));
            }
        }
        return result.size() >= 3 ? result : new ArrayList<Vector2Dd>();
    }

    /**
    The part of a contour, convex or not, where a*x + b*y + c >= 0. The parts of
    a contour that is not convex are joined by edges over the line
    */
    public static ArrayList<Vector2Dd> clipToHalfPlane(List<Vertex2D> contour, double a, double b, double c) {
        final ArrayList<Vector2Dd> clipped = new ArrayList<Vector2Dd>();
        final int n = contour.size();
        for ( int i = 0; i < n; i++ ) {
            final Vertex2D p = contour.get(i);
            final Vertex2D q = contour.get((i + 1) % n);
            final double fp = a * p.getX() + b * p.getY() + c;
            final double fq = a * q.getX() + b * q.getY() + c;
            if ( fp >= 0.0 ) {
                clipped.add(new Vector2Dd(p.getX(), p.getY()));
            }
            if ( (fp >= 0.0) != (fq >= 0.0) ) {
                final double t = fp / (fp - fq);
                clipped.add(new Vector2Dd(p.getX() + t * (q.getX() - p.getX()), p.getY() + t * (q.getY() - p.getY())));
            }
        }
        return clipped;
    }

    /** Whether the segment, inside the convex polygon, lies on one of its edges (on the line of the edge) */
    public static boolean liesOnConvexBoundary(
        ArrayList<Vector2Dd> convex,
        Vector2Dd a,
        Vector2Dd b,
        double tolerance) {
        final int n = convex.size();
        for ( int i = 0; i < n; i++ ) {
            // The segment lies in the polygon: on the line of an edge means on the edge
            final Vector2Dd p = convex.get(i);
            final Vector2Dd edge = convex.get((i + 1) % n).subtract(p);
            final double length = edge.length();
            if ( length > 0.0
              && Math.abs(cross(edge, a.subtract(p))) <= tolerance * length
              && Math.abs(cross(edge, b.subtract(p))) <= tolerance * length ) {
                return true;
            }
        }
        return false;
    }

    /** 1 inside, 0 on the boundary (within tolerance), -1 outside; even-odd over all loops */
    public static int classifyPoint(Polygon2D polygon, Vector2Dd point, double tolerance) {
        boolean inside = false;
        for ( int l = 0; l < polygon.getLoops().size(); l++ ) {
            final List<Vertex2D> loop = polygon.getLoops().get(l).getVertices();
            final int n = loop.size();
            if ( n < 3 ) {
                continue;
            }
            for ( int i = 0, j = n - 1; i < n; j = i++ ) {
                final Vector2Dd vi = new Vector2Dd(loop.get(i).getX(), loop.get(i).getY());
                final Vector2Dd vj = new Vector2Dd(loop.get(j).getX(), loop.get(j).getY());
                if ( distanceToSegment(point, vj, vi) <= tolerance ) {
                    return 0;
                }
                if ( (vi.y() > point.y()) != (vj.y() > point.y()) ) {
                    final double x = vj.x() + (point.y() - vj.y()) * (vi.x() - vj.x()) / (vi.y() - vj.y());
                    if ( point.x() < x ) {
                        inside = !inside;
                    }
                }
            }
        }
        return inside ? 1 : -1;
    }

    /** Whether the polygon has a loop with 3 vertices or more */
    public static boolean hasArea(Polygon2D polygon) {
        for ( int l = 0; l < polygon.getLoops().size(); l++ ) {
            if ( polygon.getLoops().get(l).getVertices().size() >= 3 ) {
                return true;
            }
        }
        return false;
    }

    /**
    The pieces of the segment ab that lie in the closed polygon (inside or
    on its boundary), appended as pairs of points
    */
    /// BORROW: `piecesRef`: valid during the call.
    public static void clipSegmentToClosedPolygon(
        Polygon2D polygon,
        Vector2Dd a,
        Vector2Dd b,
        double tolerance,
        ArrayList<Vector2Dd> piecesRef) {
        final Vector2Dd d = b.subtract(a);
        final double length = d.length();
        if ( length <= tolerance ) {
            return;
        }
        // Parameters of the crossings with the edges, sorted (insertion sort)
        final double[] cuts = new double[MAXIMUM_CUTS + 2];
        int numberOfCuts = 0;
        cuts[numberOfCuts++] = 0.0;
        for ( int l = 0; l < polygon.getLoops().size(); l++ ) {
            final List<Vertex2D> loop = polygon.getLoops().get(l).getVertices();
            final int n = loop.size();
            if ( n < 3 ) {
                continue;
            }
            for ( int i = 0; i < n && numberOfCuts < MAXIMUM_CUTS; i++ ) {
                final Vector2Dd p = new Vector2Dd(loop.get(i).getX(), loop.get(i).getY());
                final Vector2Dd q = new Vector2Dd(loop.get((i + 1) % n).getX(), loop.get((i + 1) % n).getY());
                final Vector2Dd e = q.subtract(p);
                final double denominator = cross(d, e);
                if ( Math.abs(denominator) <= 1.0e-12 * length * e.length() ) {
                    continue;
                }
                final Vector2Dd ap = p.subtract(a);
                final double t = cross(ap, e) / denominator;
                final double u = cross(ap, d) / denominator;
                if ( t > 0.0 && t < 1.0 && u >= 0.0 && u <= 1.0 ) {
                    cuts[numberOfCuts++] = t;
                }
            }
        }
        cuts[numberOfCuts++] = 1.0;
        for ( int i = 1; i < numberOfCuts; i++ ) {
            final double t = cuts[i];
            int j = i - 1;
            while ( j >= 0 && cuts[j] > t ) {
                cuts[j + 1] = cuts[j];
                j--;
            }
            cuts[j + 1] = t;
        }

        // Keep the intervals whose midpoint is in the closed polygon, merging neighbors
        boolean open = false;
        double start = 0.0;
        double end = 0.0;
        for ( int i = 0; i + 1 < numberOfCuts; i++ ) {
            if ( (cuts[i + 1] - cuts[i]) * length <= 0.0 ) {
                continue;
            }
            final Vector2Dd middle = a.add(d.multiply(0.5 * (cuts[i] + cuts[i + 1])));
            if ( classifyPoint(polygon, middle, tolerance) >= 0 ) {
                if ( !open ) {
                    open = true;
                    start = cuts[i];
                }
                end = cuts[i + 1];
            }
            else if ( open ) {
                piecesRef.add(a.add(d.multiply(start)));
                piecesRef.add(a.add(d.multiply(end)));
                open = false;
            }
        }
        if ( open ) {
            piecesRef.add(a.add(d.multiply(start)));
            piecesRef.add(a.add(d.multiply(end)));
        }
    }

    /** Fills a new polygon (one empty loop, as constructed) with one loop of the points */
    /// BORROW: `targetRef`: valid during the call.
    public static void setPolygon(List<Vector2Dd> points, Polygon2D targetRef) {
        for ( int i = 0; i < points.size(); i++ ) {
            targetRef.addVertex(points.get(i).x(), points.get(i).y());
        }
    }

    /** Fills a new polygon (one empty loop, as constructed) with the loops of source with 3 vertices or more */
    /// BORROW: `targetRef`: valid during the call.
    public static void copyPolygon(Polygon2D source, Polygon2D targetRef) {
        boolean first = true;
        for ( int l = 0; l < source.getLoops().size(); l++ ) {
            final List<Vertex2D> loop = source.getLoops().get(l).getVertices();
            if ( loop.size() < 3 ) {
                continue;
            }
            if ( !first ) {
                targetRef.nextLoop();
            }
            first = false;
            for ( int i = 0; i < loop.size(); i++ ) {
                targetRef.addVertex(loop.get(i).getX(), loop.get(i).getY());
            }
        }
    }

    /**
    Fills a new polygon with the loops of source cleaned for the
    Weiler-Atherton clipper: without vertices closer than mergeDistance to the
    previous one, without collinear vertices (spikes included), and without
    the loops left with less than 3 vertices or thinner than minimumWidth
    (2 area / perimeter)
    */
    /// BORROW: `targetRef`: valid during the call.
    public static void sanitizePolygon(Polygon2D source, double mergeDistance, double minimumWidth, Polygon2D targetRef) {
        boolean first = true;
        final ArrayList<Vector2Dd> loop = new ArrayList<>();
        for ( int l = 0; l < source.getLoops().size(); l++ ) {
            final List<Vertex2D> vertices = source.getLoops().get(l).getVertices();
            loop.clear();
            for ( int i = 0; i < vertices.size(); i++ ) {
                final Vector2Dd p = new Vector2Dd(vertices.get(i).getX(), vertices.get(i).getY());
                if ( loop.size() == 0 || p.subtract(loop.get(loop.size() - 1)).length() > mergeDistance ) {
                    loop.add(p);
                }
            }
            while ( loop.size() > 1 && loop.get(0).subtract(loop.get(loop.size() - 1)).length() <= mergeDistance ) {
                loop.remove(loop.size() - 1);
            }
            // Collinear vertices, until none is left
            boolean removed = true;
            while ( removed && loop.size() >= 3 ) {
                removed = false;
                final int n = loop.size();
                for ( int i = 0; i < n && !removed; i++ ) {
                    final Vector2Dd a = loop.get((i + n - 1) % n);
                    final Vector2Dd b = loop.get(i);
                    final Vector2Dd c = loop.get((i + 1) % n);
                    final Vector2Dd ac = c.subtract(a);
                    final double acLength = ac.length();
                    final double distance = acLength > 0.0
                        ? Math.abs(cross(ac, b.subtract(a))) / acLength
                        : b.subtract(a).length();
                    if ( distance <= mergeDistance ) {
                        loop.remove(i);
                        removed = true;
                    }
                }
            }
            if ( loop.size() < 3 ) {
                continue;
            }
            double perimeter = 0.0;
            final int n = loop.size();
            for ( int i = 0; i < n; i++ ) {
                perimeter += loop.get((i + 1) % n).subtract(loop.get(i)).length();
            }
            if ( Math.abs(doubleSignedArea(loop)) < minimumWidth * perimeter ) {
                continue;
            }
            if ( !first ) {
                targetRef.nextLoop();
            }
            first = false;
            for ( int i = 0; i < n; i++ ) {
                targetRef.addVertex(loop.get(i).x(), loop.get(i).y());
            }
        }
    }

    private static boolean lexicographicallyBefore(Vector2Dd a, Vector2Dd b) {
        return a.x() < b.x() || (a.x() == b.x() && a.y() < b.y());
    }

    /**
    The convex hull of the points, counter clockwise, without collinear
    points (Andrew's monotone chain); fewer than 3 points when they are
    collinear
    */
    /// BORROW: `hullRef`: valid during the call.
    public static void convexHull(List<Vector2Dd> points, ArrayList<Vector2Dd> hullRef) {
        hullRef.clear();
        final int n = points.size();
        // Bottom-up merge sort by x, then y
        final ArrayList<Vector2Dd> sorted = new ArrayList<>(points);
        final ArrayList<Vector2Dd> buffer = new ArrayList<>(points);
        for ( int width = 1; width < n; width *= 2 ) {
            for ( int low = 0; low < n; low += 2 * width ) {
                final int middle = low + width < n ? low + width : n;
                final int high = low + 2 * width < n ? low + 2 * width : n;
                int i = low;
                int j = middle;
                for ( int k = low; k < high; k++ ) {
                    if ( i < middle && (j >= high || !lexicographicallyBefore(sorted.get(j), sorted.get(i))) ) {
                        buffer.set(k, sorted.get(i++));
                    }
                    else {
                        buffer.set(k, sorted.get(j++));
                    }
                }
            }
            for ( int k = 0; k < n; k++ ) {
                sorted.set(k, buffer.get(k));
            }
        }
        if ( n < 3 ) {
            hullRef.addAll(sorted);
            return;
        }
        // Lower chain, then upper chain; a point making no left turn is dropped
        final ArrayList<Vector2Dd> chain = new ArrayList<>();
        for ( int pass = 0; pass < 2; pass++ ) {
            final int start = chain.size();
            for ( int k = 0; k < n; k++ ) {
                final Vector2Dd p = sorted.get(pass == 0 ? k : n - 1 - k);
                while ( chain.size() >= start + 2
                  && cross(chain.get(chain.size() - 1).subtract(chain.get(chain.size() - 2)),
                           p.subtract(chain.get(chain.size() - 2))) <= 0.0 ) {
                    chain.remove(chain.size() - 1);
                }
                chain.add(p);
            }
            // The last point of a chain is the first of the other
            chain.remove(chain.size() - 1);
        }
        hullRef.addAll(chain);
    }
}
