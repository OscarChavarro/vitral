package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.homogeneousPolygonClipper;

import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Vector4Dd;

/**
Clipping stage of the viewing pipeline [FOLE1992].6.5: clips points,
segments and polygons given in homogeneous clip coordinates (the result of
the projection matrix of a camera, see `Camera.calculateProjectionMatrix`)
against the six planes `-w <= x, y, z <= w` of the canonical view volume.

Clipping before the perspective division works the same for perspective and
orthogonal cameras, and keeps the parts of a primitive that are behind the
viewer out of the image. Every presentation of 3D primitives over a plane
shares it: the OpenGL line renderers (wide lines), the projection of the 2D
gizmos (`Gizmo2DProjector`) and the line drawings (`ClipSpaceLineProjector`,
`HiddenLineRenderer`).
*/
public class HomogeneousPolygonClipper
{
    /// Planes a, b, c, d of the view volume: a point is inside a plane when
    /// a*x + b*y + c*z + d*w >= 0
    private static final double[][] CLIP_PLANES = {
        { 1.0, 0.0, 0.0, 1.0 },
        { -1.0, 0.0, 0.0, 1.0 },
        { 0.0, 1.0, 0.0, 1.0 },
        { 0.0, -1.0, 0.0, 1.0 },
        { 0.0, 0.0, 1.0, 1.0 },
        { 0.0, 0.0, -1.0, 1.0 }
    };

    private HomogeneousPolygonClipper()
    {
    }

    /**
    @param point point in clip coordinates
    @return true if the point is inside (or over the border of) the view
    volume
    */
    public static boolean contains(Vector4Dd point)
    {
        for ( double[] plane : CLIP_PLANES ) {
            if ( evaluate(plane, point) < 0.0 ) {
                return false;
            }
        }
        return true;
    }

    /**
    Clips a segment, one plane after the other (the parametric clipping of
    Cyrus-Beck reduced to the planes of the canonical volume).
    @param start first end point, in clip coordinates
    @param end second end point, in clip coordinates
    @return the two end points of the part of the segment inside the view
    volume, or null if no part of it is inside
    */
    public static Vector4Dd[] clipSegment(Vector4Dd start, Vector4Dd end)
    {
        Vector4Dd clippedStart = start;
        Vector4Dd clippedEnd = end;

        for ( double[] plane : CLIP_PLANES ) {
            double d0 = evaluate(plane, clippedStart);
            double d1 = evaluate(plane, clippedEnd);

            if ( d0 < 0.0 && d1 < 0.0 ) {
                return null;
            }
            if ( d0 < 0.0 || d1 < 0.0 ) {
                double denominator = d0 - d1;
                if ( Math.abs(denominator) < VSDK.EPSILON ) {
                    return null;
                }
                Vector4Dd intersection = interpolate(clippedStart, clippedEnd,
                    d0 / denominator);
                if ( d0 < 0.0 ) {
                    clippedStart = intersection;
                }
                else {
                    clippedEnd = intersection;
                }
            }
        }
        return new Vector4Dd[] {clippedStart, clippedEnd};
    }

    /**
    Clips a simple polygon (convex or not) with the algorithm of
    Sutherland-Hodgman.
    @param polygon vertices, in order, in clip coordinates
    @return the vertices of the part of the polygon inside the view volume,
    empty if it has less than 3 vertices
    */
    public static List<Vector4Dd> clipPolygon(List<Vector4Dd> polygon)
    {
        List<Vector4Dd> result = polygon;

        for ( double[] plane : CLIP_PLANES ) {
            result = clipPolygonByPlane(result, plane);
            if ( result.size() < 3 ) {
                return new ArrayList<Vector4Dd>();
            }
        }
        return result;
    }

    /**
    The part of a polygon where a*x + b*y + c*z + d*w >= 0
    @param planeRef the four coefficients of the plane
    */
    /// BORROW: `planeRef`: valid during the call.
    public static List<Vector4Dd> clipPolygonByPlane(List<Vector4Dd> polygon,
                                                     double[] planeRef)
    {
        List<Vector4Dd> result = new ArrayList<Vector4Dd>(polygon.size() + 2);
        int n = polygon.size();

        for ( int i = 0; i < n; i++ ) {
            Vector4Dd current = polygon.get(i);
            Vector4Dd next = polygon.get((i + 1) % n);
            double dc = evaluate(planeRef, current);
            double dn = evaluate(planeRef, next);

            if ( dc >= 0.0 ) {
                result.add(current);
            }
            if ( (dc >= 0.0) != (dn >= 0.0) ) {
                result.add(interpolate(current, next, dc / (dc - dn)));
            }
        }
        return result;
    }

    private static Vector4Dd interpolate(Vector4Dd a, Vector4Dd b, double t)
    {
        return a.multiply(1.0 - t).add(b.multiply(t));
    }

    /// BORROW: `planeRef`: valid during the call.
    private static double evaluate(double[] planeRef, Vector4Dd point)
    {
        return planeRef[0] * point.x() + planeRef[1] * point.y() +
            planeRef[2] * point.z() + planeRef[3] * point.w();
    }
}
