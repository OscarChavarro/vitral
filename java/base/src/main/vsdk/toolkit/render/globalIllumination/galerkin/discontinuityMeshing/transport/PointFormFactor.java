package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Analytic, unoccluded form factor from a point with a normal to a triangle
that emits from its front side (Lambert's contour integral,
F = 1 / (2 pi) sum over the edges of beta_i n . (R_i x R_i+1) / |R_i x R_i+1|).
The part of the triangle behind the tangent plane of the point is clipped
away first. Stateless.
*/
public final class PointFormFactor {
    private static final int MAXIMUM_VERTICES = 4;

    private PointFormFactor() {
    }

    /**
    @param point the receiving point
    @param normal its unit normal
    @param verticesRef the triangle
    @param sourceNormal the unit normal of the triangle, the side it emits to
    */
    /// BORROW: `verticesRef`: valid during the call.
    public static double toTriangle(
        Vector3Dd point,
        Vector3Dd normal,
        Vector3Dd[] verticesRef,
        Vector3Dd sourceNormal) {
        // The point must be in front of the source
        if ( sourceNormal.dotProduct(point.subtract(verticesRef[0])) <= 0.0 ) {
            return 0.0;
        }
        // Clip the triangle to the half space in front of the point's tangent plane
        final Vector3Dd[] clipped = new Vector3Dd[MAXIMUM_VERTICES];
        int n = 0;
        for ( int i = 0; i < 3; i++ ) {
            final Vector3Dd s = verticesRef[i];
            final Vector3Dd t = verticesRef[(i + 1) % 3];
            final double fs = normal.dotProduct(s.subtract(point));
            final double ft = normal.dotProduct(t.subtract(point));
            if ( fs >= 0.0 ) {
                clipped[n++] = s;
            }
            if ( (fs >= 0.0) != (ft >= 0.0) ) {
                clipped[n++] = s.add(t.subtract(s).multiply(fs / (fs - ft)));
            }
        }
        if ( n < 3 ) {
            return 0.0;
        }
        double sum = 0.0;
        for ( int i = 0; i < n; i++ ) {
            final Vector3Dd a = clipped[i].subtract(point);
            final Vector3Dd b = clipped[(i + 1) % n].subtract(point);
            final double la = a.length();
            final double lb = b.length();
            if ( la <= 0.0 || lb <= 0.0 ) {
                continue;
            }
            final Vector3Dd cross = a.crossProduct(b);
            final double crossLength = cross.length();
            if ( crossLength <= 0.0 ) {
                continue;
            }
            double cosine = a.dotProduct(b) / (la * lb);
            cosine = cosine > 1.0 ? 1.0 : (cosine < -1.0 ? -1.0 : cosine);
            sum += Math.acos(cosine) * normal.dotProduct(cross) / crossLength;
        }
        final double formFactor = Math.abs(sum) / (2.0 * Math.PI);
        return formFactor > 1.0 ? 1.0 : formFactor;
    }
}
