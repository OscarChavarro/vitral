package vsdk.toolkit.render.jogl;

import java.util.ArrayList;

import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.render.CurvedArrowOverPlaneBuilder;

/**
Draws, in OpenGL immediate mode, the lines of an arrow curved over a plane
(see `CurvedArrowOverPlaneBuilder`).
*/
public class Jogl2CurvedArrowOverPlaneRenderer extends Jogl2Renderer
{
    private static final double DEFAULT_CURVE_OFFSET_PERCENT = 0.1;

    public static void draw(GL2 gl,
        Vector3Dd startPoint,
        Vector3Dd endPoint,
        InfinitePlane plane,
        double invert,
        double sizePercent)
    {
        draw(gl, startPoint, endPoint, plane, invert, sizePercent,
            DEFAULT_CURVE_OFFSET_PERCENT);
    }

    public static void draw(GL2 gl,
        Vector3Dd startPoint,
        Vector3Dd endPoint,
        InfinitePlane plane,
        double invert,
        double sizePercent,
        double curveOffsetPercent)
    {
        if ( gl == null || startPoint == null || endPoint == null || plane == null ) {
            return;
        }

        Vector3Dd planeNormal = plane.getNormal();
        if ( planeNormal == null ) {
            return;
        }

        ArrayList<Vector3Dd> segments = CurvedArrowOverPlaneBuilder.buildSegments(
            startPoint, endPoint, planeNormal, invert, sizePercent,
            curveOffsetPercent);

        gl.glBegin(GL.GL_LINES);
        for ( Vector3Dd p : segments ) {
            gl.glVertex3d(p.x(), p.y(), p.z());
        }
        gl.glEnd();
    }
}
