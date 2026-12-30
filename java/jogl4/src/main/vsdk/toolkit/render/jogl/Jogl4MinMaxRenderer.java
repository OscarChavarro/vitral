package vsdk.toolkit.render.jogl;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.render.BoundingBoxPainter;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

public class Jogl4MinMaxRenderer extends Jogl4Renderer {
    public static void draw(GL4 gl, Geometry geometry, Camera camera)
    {
        draw(gl, geometry, camera, Matrix4x4d.identityMatrix());
    }

    public static void draw(GL4 gl, Geometry geometry, Camera camera, Matrix4x4d modelViewLocal)
    {
        if ( geometry == null ) {
            return;
        }
        draw(gl, geometry.getMinMax(), camera, modelViewLocal);
    }

    public static void draw(GL4 gl, double[] minmax, Camera camera)
    {
        draw(gl, minmax, camera, Matrix4x4d.identityMatrix());
    }

    public static void draw(GL4 gl, double[] minmax, Camera camera, Matrix4x4d modelViewLocal)
    {
        if ( gl == null || minmax == null || minmax.length < 6 || camera == null ) {
            return;
        }

        Gizmo3DDrawList lines = new Gizmo3DDrawList();

        BoundingBoxPainter.paintEdges(lines, minmax);
        Matrix4x4d local = (modelViewLocal != null)
            ? modelViewLocal
            : Matrix4x4d.identityMatrix();
        Matrix4x4d mvp = camera.calculateProjectionMatrix().multiply(local);

        Jogl4LineRenderer.drawLineList(gl, mvp, lines);
    }

    public static void dispose(GL4 gl)
    {
        Jogl4LineRenderer.release(gl);
    }
}
