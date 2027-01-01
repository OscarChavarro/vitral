package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
The central projection of a point onto a plane, for the discontinuity location
([ATHE1978]): from a source vertex through an occluder point (VE events,
shadow of the occluder), or from a source point through an occluder vertex
(EV events). A plane is n . p + c = 0, with signed distance n . p + c.
Stateless.
*/
public final class CentralProjection {
    private CentralProjection() {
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
