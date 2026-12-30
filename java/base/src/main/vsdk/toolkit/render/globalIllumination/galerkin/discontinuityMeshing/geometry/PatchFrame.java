package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.PlanarFace;

/**
Orthonormal 2D frame of the plane of a patch: origin at vertex 0, x axis
along edge 0, y axis = normal x x axis. Lengths and angles in the frame are
the ones in space, so the 2D computations of the discontinuity meshing
(splitting, point location, Delaunay quality) are metric, which the (u, v)
parameters of a quadrilateral are not. The vertices of a patch, counter
clockwise around its normal, are counter clockwise in the frame.
Immutable.
*/
public final class PatchFrame {
    private final Vector3Dd origin;
    private final Vector3Dd xAxis;
    private final Vector3Dd yAxis;
    private final Vector3Dd normal;

    public PatchFrame() {
        origin = new Vector3Dd();
        xAxis = new Vector3Dd(1.0, 0.0, 0.0);
        yAxis = new Vector3Dd(0.0, 1.0, 0.0);
        normal = new Vector3Dd(0.0, 0.0, 1.0);
    }

    public PatchFrame(PlanarFace face) {
        origin = face.getPosition(0);
        normal = face.getNormal();
        final Vector3Dd edge = face.getPosition(1).subtract(origin);
        // Remove the normal component, so that the frame is orthonormal even when
        // the stored normal and the edge are not exactly perpendicular
        xAxis = edge.subtract(normal.multiply(edge.dotProduct(normal))).normalizedFast();
        yAxis = normal.crossProduct(xAxis);
    }

    /** Coordinates in the frame of the orthogonal projection of a point on the plane */
    public Vector2Dd toPlane(Vector3Dd point) {
        final Vector3Dd d = point.subtract(origin);
        return new Vector2Dd(d.dotProduct(xAxis), d.dotProduct(yAxis));
    }

    /** Point in space of the frame coordinates */
    public Vector3Dd toSpace(Vector2Dd point) {
        return origin.add(xAxis.multiply(point.x())).add(yAxis.multiply(point.y()));
    }

    public Vector3Dd getOrigin() {
        return origin;
    }

    public Vector3Dd getXAxis() {
        return xAxis;
    }

    public Vector3Dd getYAxis() {
        return yAxis;
    }

    public Vector3Dd getNormal() {
        return normal;
    }
}
