package vsdk.toolkit.render.jogl.gizmo;

import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.gizmo.InfinitePlaneGizmo;
import vsdk.toolkit.gui.gizmo.RotateGizmo;
import vsdk.toolkit.gui.gizmo.ScaleGizmo;
import vsdk.toolkit.gui.gizmo.TranslateGizmo;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.gizmo.InfinitePlaneGizmo3DPainter;
import vsdk.toolkit.render.gizmo.RotateGizmo3DPainter;
import vsdk.toolkit.render.gizmo.ScaleGizmo3DPainter;
import vsdk.toolkit.render.gizmo.TranslateGizmo3DPainter;
import vsdk.toolkit.render.jogl.Jogl2Renderer;

/**
Draws the world space primitives of the gizmos (see `Gizmo3DDrawList`, built
by the 3D painters of `vsdk.toolkit.render.gizmo`) in OpenGL immediate mode,
the same primitives the GL4 adapter draws: the opaque ones first and then
the translucent ones, blended and without depth writes. Lines use the wide
lines of OpenGL, and their depth bias is a translation in clip space.

Usage (render thread, once per frame, after the transformation matrix of the
gizmo has been set):
<pre>
    Jogl2Gizmo3DDrawListRenderer.drawTranslateGizmo(gl, gizmo, camera);
</pre>
*/
public class Jogl2Gizmo3DDrawListRenderer extends Jogl2Renderer
{
    private Jogl2Gizmo3DDrawListRenderer()
    {
    }

    /**
    Draws the primitives of a list over the current contents of the surface,
    with the current state of the depth test. The matrices and the state
    changed are restored.
    @param gl OpenGL context
    @param list primitives to draw
    @param modelViewProjection matrix that takes them to clip space
    */
    public static void draw(GL2 gl, Gizmo3DDrawList list,
                            Matrix4x4d modelViewProjection)
    {
        if ( gl == null || list == null ) {
            return;
        }
        boolean translucentPass = false;

        gl.glPushAttrib(GL2.GL_ENABLE_BIT | GL2.GL_COLOR_BUFFER_BIT |
            GL2.GL_DEPTH_BUFFER_BIT | GL2.GL_LINE_BIT | GL2.GL_POINT_BIT |
            GL2.GL_POLYGON_BIT);
        gl.glDisable(GL2.GL_LIGHTING);
        gl.glDisable(GL.GL_TEXTURE_2D);
        gl.glDisable(GL.GL_CULL_FACE);
        gl.glDepthMask(true);
        gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2.GL_FILL);
        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glPushMatrix();
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glPushMatrix();
        gl.glLoadIdentity();
        for ( Gizmo3DDrawList.Primitive p : list.getPrimitivesInDrawingOrder() ) {
            if ( p.isTranslucent() && !translucentPass ) {
                translucentPass = true;
                gl.glEnable(GL.GL_BLEND);
                gl.glBlendFunc(GL.GL_SRC_ALPHA, GL.GL_ONE_MINUS_SRC_ALPHA);
                gl.glDepthMask(false);
            }
            // The depth bias moves the primitive along z in clip space
            Matrix4x4d m = Matrix4x4d.identityMatrix()
                .withVal(2, 3, p.getDepthBias()).multiply(modelViewProjection);
            gl.glMatrixMode(GL2.GL_PROJECTION);
            gl.glLoadMatrixd(m.exportToDoubleArrayColumnOrder(), 0);
            gl.glMatrixMode(GL2.GL_MODELVIEW);
            if ( p.getKind() == Gizmo3DDrawList.Kind.LINES ) {
                gl.glLineWidth((float)p.getLineWidth());
            }
            else if ( p.getKind() == Gizmo3DDrawList.Kind.POINTS ) {
                gl.glPointSize((float)p.getPointSize());
            }
            gl.glBegin(primitiveType(p.getKind()));
            for ( int i = 0; i < p.getNumberOfVertices(); i++ ) {
                ColorRgb c = p.getColor(i);
                Vector3Dd v = p.getVertex(i);
                gl.glColor4d(c.r(), c.g(), c.b(), p.getOpacity());
                gl.glVertex3d(v.x(), v.y(), v.z());
            }
            gl.glEnd();
        }
        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glPopMatrix();
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glPopMatrix();
        gl.glPopAttrib();
    }

    /**
    Draws the primitives of a list as `draw` does, with the current
    projection and modelview matrices of OpenGL.
    @param gl OpenGL context
    @param list primitives to draw
    */
    public static void drawWithCurrentMatrices(GL2 gl, Gizmo3DDrawList list)
    {
        if ( gl == null || list == null ) {
            return;
        }
        double[] projection = new double[16];
        double[] modelView = new double[16];

        gl.glGetDoublev(GL2.GL_PROJECTION_MATRIX, projection, 0);
        gl.glGetDoublev(GL2.GL_MODELVIEW_MATRIX, modelView, 0);
        draw(gl, list, fromColumnOrder(projection).multiply(
            fromColumnOrder(modelView)));
    }

    private static Matrix4x4d fromColumnOrder(double[] values)
    {
        Matrix4x4d m = new Matrix4x4d();

        for ( int i = 0; i < 16; i++ ) {
            m = m.withVal(i % 4, i / 4, values[i]);
        }
        return m;
    }

    private static int primitiveType(Gizmo3DDrawList.Kind kind)
    {
        return switch ( kind ) {
            case TRIANGLES -> GL.GL_TRIANGLES;
            case TRIANGLE_STRIP -> GL.GL_TRIANGLE_STRIP;
            case TRIANGLE_FAN -> GL.GL_TRIANGLE_FAN;
            case LINES -> GL.GL_LINES;
            case POINTS -> GL.GL_POINTS;
        };
    }

    private static void drawWithDepthTest(GL2 gl, Gizmo3DDrawList list,
                                          Camera camera)
    {
        gl.glEnable(GL.GL_DEPTH_TEST);
        draw(gl, list, camera.calculateProjectionMatrix());
    }

    /**
    @param gl OpenGL context
    @param gizmo gizmo to draw; its transformation matrix must be set
    @param camera camera that views the gizmo
    */
    public static void drawTranslateGizmo(GL2 gl, TranslateGizmo gizmo,
                                          Camera camera)
    {
        if ( gl == null || gizmo == null || camera == null ) {
            return;
        }
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        TranslateGizmo3DPainter.paint(list, gizmo);
        drawWithDepthTest(gl, list, camera);
    }

    /**
    @param gl OpenGL context
    @param gizmo gizmo to draw; its transformation matrix must be set
    @param camera camera that views the gizmo
    */
    public static void drawRotateGizmo(GL2 gl, RotateGizmo gizmo, Camera camera)
    {
        if ( gl == null || gizmo == null || camera == null ) {
            return;
        }
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        RotateGizmo3DPainter.paint(list, gizmo);
        drawWithDepthTest(gl, list, camera);
    }

    /**
    @param gl OpenGL context
    @param gizmo gizmo to draw; its transformation matrix and scale must be
    set
    @param camera camera that views the gizmo
    */
    public static void drawScaleGizmo(GL2 gl, ScaleGizmo gizmo, Camera camera)
    {
        if ( gl == null || gizmo == null || camera == null ) {
            return;
        }
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        ScaleGizmo3DPainter.paint(list, gizmo);
        drawWithDepthTest(gl, list, camera);
    }

    /**
    @param gl OpenGL context
    @param gizmo gizmo to draw
    @param camera camera that views the gizmo
    */
    public static void drawInfinitePlaneGizmo(GL2 gl, InfinitePlaneGizmo gizmo,
                                              Camera camera)
    {
        if ( gl == null || gizmo == null || camera == null ) {
            return;
        }
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        InfinitePlaneGizmo3DPainter.paint(list, gizmo, camera);
        drawWithDepthTest(gl, list, camera);
    }
}
