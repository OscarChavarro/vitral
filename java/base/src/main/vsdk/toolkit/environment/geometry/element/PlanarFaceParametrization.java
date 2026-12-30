package vsdk.toolkit.environment.geometry.element;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/**
Point in face tests of a `PlanarFace`, on coordinates already projected along
the dominant axis of the face: the one copy of that arithmetic, shared by
`PlanarFace` and by the flat tables of faces that the ray queries read
(`PlanarFaceTable`).

Java adaptation: the vertices are read from `vertices[offset]` on, where the
C++ port receives a pointer into the table.
*/
public final class PlanarFaceParametrization {
    public static final double EPSILON = 1e-6;

    private PlanarFaceParametrization() {
    }

    private static double determinant(Vector2Dd a, Vector2Dd b) {
        return a.x() * b.y() - a.y() * b.x();
    }

    private static double clipToUnitInterval(double x) {
        if ( x < EPSILON ) {
            return EPSILON;
        }
        return x > (1.0 - EPSILON) ? 1.0 - EPSILON : x;
    }

    /**
    Barycentric (u, v) of a point in the triangle. Didier Badouel, Graphics
    Gems I, p390
    @param verticesRef the two projected coordinates of each vertex
    @param offset index of the first coordinate in vertices
    */
    /// BORROW: `verticesRef`, `uvRef`: valid during the call.
    public static boolean triangle(double pointA, double pointB, double[] verticesRef, int offset, Vector2Dd uvRef) {
        final double u0 = verticesRef[offset];
        final double v0 = verticesRef[offset + 1];
        final double a1 = verticesRef[offset + 2];
        final double b1 = verticesRef[offset + 3];
        final double a2 = verticesRef[offset + 4];
        final double b2 = verticesRef[offset + 5];
        final Vector2Dd p0 = new Vector2Dd(pointA - u0, pointB - v0);
        final Vector2Dd p1 = new Vector2Dd(a1 - u0, b1 - v0);
        final Vector2Dd p2 = new Vector2Dd(a2 - u0, b2 - v0);

        double alpha;
        double beta;
        if ( p1.x() < -EPSILON || p1.x() > EPSILON ) {
            beta = (p0.y() * p1.x() - p0.x() * p1.y()) / (p2.y() * p1.x() - p2.x() * p1.y());
            if ( beta >= 0.0 && beta <= 1.0 ) {
                alpha = (p0.x() - beta * p2.x()) / p1.x();
            } else {
                return false;
            }
        } else {
            beta = p0.x() / p2.x();
            if ( beta >= 0.0 && beta <= 1.0 ) {
                alpha = (p0.y() - beta * p2.y()) / p1.y();
            } else {
                return false;
            }
        }
        uvRef.setX(alpha);
        uvRef.setY(beta);
        return !(alpha < 0.0 || (alpha + beta) > 1.0);
    }

    /**
    Bi-linear (u, v) of a point in the quadrilateral. Christophe Schlick and
    Gilles Subrenat, "Ray Intersection of Tessellated Surfaces: Quadrangles
    versus Triangles", Graphics Gems V, pages 232-241
    @param verticesRef the two projected coordinates of each vertex
    @param offset index of the first coordinate in vertices
    */
    /// BORROW: `verticesRef`, `uvRef`: valid during the call.
    public static boolean quadrilateral(double pointA, double pointB, double[] verticesRef, int offset, Vector2Dd uvRef) {
        final Vector2Dd A = new Vector2Dd(verticesRef[offset], verticesRef[offset + 1]);
        final Vector2Dd B = new Vector2Dd(verticesRef[offset + 2], verticesRef[offset + 3]);
        final Vector2Dd C = new Vector2Dd(verticesRef[offset + 4], verticesRef[offset + 5]);
        final Vector2Dd D = new Vector2Dd(verticesRef[offset + 6], verticesRef[offset + 7]);
        final Vector2Dd M = new Vector2Dd(pointA, pointB);

        final Vector2Dd AB = new Vector2Dd(B.x() - A.x(), B.y() - A.y());
        final Vector2Dd BC = new Vector2Dd(C.x() - B.x(), C.y() - B.y());
        final Vector2Dd CD = new Vector2Dd(D.x() - C.x(), D.y() - C.y());
        final Vector2Dd AD = new Vector2Dd(D.x() - A.x(), D.y() - A.y());
        Vector2Dd AE = new Vector2Dd(CD.x() + AB.x(), CD.y() + AB.y());
        AE = new Vector2Dd(-AE.x(), -AE.y());
        final Vector2Dd AM = new Vector2Dd(M.x() - A.x(), M.y() - A.y());

        double u = -1.0;
        double v = -1.0;
        boolean isInside = false;
        double a;
        double b;
        double c;

        if ( Math.abs(determinant(AB, CD)) < EPSILON ) {
            // AB parallel to CD
            final Vector2Dd vector = new Vector2Dd(AB.x() - CD.x(), AB.y() - CD.y());
            v = determinant(AM, vector) / determinant(AD, vector);
            if ( (v >= 0.0) && (v <= 1.0) ) {
                b = determinant(AB, AD) - determinant(AM, AE);
                c = determinant(AM, AD);
                u = Math.abs(b) < EPSILON ? -1 : c / b;
                isInside = ((u >= 0.0) && (u <= 1.0));
            }
        } else if ( Math.abs(determinant(BC, AD)) < EPSILON ) {
            // AD parallel to BC
            final Vector2Dd vector = new Vector2Dd(AD.x() + BC.x(), AD.y() + BC.y());
            u = determinant(AM, vector) / determinant(AB, vector);
            if ( (u >= 0.0) && (u <= 1.0) ) {
                b = determinant(AD, AB) - determinant(AM, AE);
                c = determinant(AM, AB);
                v = Math.abs(b) < EPSILON ? -1 : c / b;
                isInside = ((v >= 0.0) && (v <= 1.0));
            }
        } else {
            // General case
            a = determinant(AB, AE);
            c = -determinant(AM, AD);
            b = determinant(AB, AD) - determinant(AM, AE);
            a = -0.5 / a;
            b *= a;
            c *= (a + a);
            double sqrtDelta = b * b + c;
            if ( sqrtDelta >= 0.0 ) {
                sqrtDelta = Math.sqrt(sqrtDelta);
                u = b - sqrtDelta;
                if ( (u < 0.0) || (u > 1.0) ) {
                    // To choose u between 0 and 1
                    u = b + sqrtDelta;
                }
                if ( (u >= 0.0) && (u <= 1.0) ) {
                    v = AD.x() + u * AE.x();
                    if ( Math.abs(v) < EPSILON ) {
                        v = (AM.y() - u * AB.y()) / (AD.y() + u * AE.y());
                    } else {
                        v = (AM.x() - u * AB.x()) / v;
                    }
                    isInside = ((v >= 0.0) && (v <= 1.0));
                }
            } else {
                u = v = -1.0;
            }
        }

        uvRef.setX(clipToUnitInterval(u));
        uvRef.setY(clipToUnitInterval(v));
        return isInside;
    }
}
