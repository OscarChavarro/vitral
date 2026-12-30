package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
The 3D operations of the discontinuity location: clipping a convex polygon
by a half space, and the central projection of a point onto a plane
([ATHE1978]): from a source vertex through an occluder point (VE events,
shadow of the occluder), or from a source point through an occluder vertex
(EV events). A plane is n . p + c = 0, with signed distance n . p + c.
Stateless.
*/
public final class CentralProjection {
    private CentralProjection() {
    }

    /** Keeps the part of the convex polygon where n . p + c >= minimumDistance */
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

    /**
    The point where the line from center through point meets the plane;
    center must be farther from the plane than point, on the same side
    */
    public static Vector3Dd project(
        Vector3Dd center,
        Vector3Dd point,
        Vector3Dd normal,
        double constant) {
        final double dc = normal.dotProduct(center) + constant;
        final double dp = normal.dotProduct(point) + constant;
        final double t = dc / (dc - dp);
        return center.add(point.subtract(center).multiply(t));
    }
}
