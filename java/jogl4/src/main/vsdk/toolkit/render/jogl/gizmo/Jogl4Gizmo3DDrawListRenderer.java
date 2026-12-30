package vsdk.toolkit.render.jogl.gizmo;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.gizmo.InfinitePlaneGizmo;
import vsdk.toolkit.gui.gizmo.ReferenceFrameGizmo;
import vsdk.toolkit.gui.gizmo.RotateGizmo;
import vsdk.toolkit.gui.gizmo.ScaleGizmo;
import vsdk.toolkit.gui.gizmo.TranslateGizmo;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.gizmo.InfinitePlaneGizmo3DPainter;
import vsdk.toolkit.render.gizmo.ReferenceFrameGizmo3DPainter;
import vsdk.toolkit.render.gizmo.RotateGizmo3DPainter;
import vsdk.toolkit.render.gizmo.ScaleGizmo3DPainter;
import vsdk.toolkit.render.gizmo.TranslateGizmo3DPainter;
import vsdk.toolkit.render.jogl.Jogl4ColoredPrimitiveRenderer;
import vsdk.toolkit.render.jogl.Jogl4LineRenderer;
import vsdk.toolkit.render.jogl.Jogl4Renderer;

/**
Draws the world space primitives of the gizmos (see `Gizmo3DDrawList`, built
by the 3D painters of `vsdk.toolkit.render.gizmo`) with the GL4 core
pipeline: the triangles with `Jogl4ColoredPrimitiveRenderer` and the lines
and points with `Jogl4LineRenderer`, the opaque ones first and then the translucent
ones, blended and without depth writes.

Usage (render thread, once per frame, after the transformation matrix of the
gizmo has been set):
<pre>
    Jogl4Gizmo3DDrawListRenderer.drawTranslateGizmo(gl, gizmo, camera);
</pre>
*/
public class Jogl4Gizmo3DDrawListRenderer extends Jogl4Renderer
{
    private Jogl4Gizmo3DDrawListRenderer()
    {
    }

    /**
    Draws the primitives of a list over the current contents of the surface,
    with the current state of the depth test. The blending and depth mask
    states changed are restored.
    @param gl OpenGL context
    @param list primitives to draw
    @param modelViewProjection matrix that takes them to clip space
    */
    public static void draw(GL4 gl, Gizmo3DDrawList list,
                            Matrix4x4d modelViewProjection)
    {
        if ( gl == null || list == null ) {
            return;
        }
        boolean translucentPass = false;

        gl.glDisable(GL4.GL_CULL_FACE);
        gl.glDepthMask(true);
        gl.glPolygonMode(GL4.GL_FRONT_AND_BACK, GL4.GL_FILL);
        for ( Gizmo3DDrawList.Primitive p : list.getPrimitivesInDrawingOrder() ) {
            if ( p.isTranslucent() && !translucentPass ) {
                translucentPass = true;
                gl.glEnable(GL4.GL_BLEND);
                gl.glBlendFunc(GL4.GL_SRC_ALPHA, GL4.GL_ONE_MINUS_SRC_ALPHA);
                gl.glDepthMask(false);
            }
            if ( p.getKind() == Gizmo3DDrawList.Kind.LINES ) {
                Jogl4LineRenderer.drawLines(gl, modelViewProjection,
                    p.buildPositions(), p.buildRgbColors(),
                    (float)p.getLineWidth(), (float)p.getDepthBias());
            }
            else if ( p.getKind() == Gizmo3DDrawList.Kind.POINTS ) {
                Jogl4LineRenderer.drawPoints(gl, modelViewProjection,
                    p.buildPositions(), p.buildRgbColors(),
                    (float)p.getPointSize(), (float)p.getDepthBias());
            }
            else {
                Jogl4ColoredPrimitiveRenderer.draw(gl, modelViewProjection,
                    primitiveType(p.getKind()), p.buildPositions(),
                    p.buildRgbaColors(), (float)p.getDepthBias());
            }
        }
        if ( translucentPass ) {
            gl.glDepthMask(true);
            gl.glDisable(GL4.GL_BLEND);
        }
    }

    private static int primitiveType(Gizmo3DDrawList.Kind kind)
    {
        return switch ( kind ) {
            case TRIANGLES -> GL4.GL_TRIANGLES;
            case TRIANGLE_STRIP -> GL4.GL_TRIANGLE_STRIP;
            case TRIANGLE_FAN -> GL4.GL_TRIANGLE_FAN;
            case LINES -> GL4.GL_LINES;
            case POINTS -> GL4.GL_POINTS;
        };
    }

    private static void drawWithDepthTest(GL4 gl, Gizmo3DDrawList list,
                                          Camera camera)
    {
        gl.glEnable(GL4.GL_DEPTH_TEST);
        draw(gl, list, camera.calculateProjectionMatrix());
    }

    /**
    @param gl OpenGL context
    @param gizmo gizmo to draw; its transformation matrix must be set
    @param camera camera that views the gizmo
    */
    public static void drawTranslateGizmo(GL4 gl, TranslateGizmo gizmo,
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
    public static void drawRotateGizmo(GL4 gl, RotateGizmo gizmo, Camera camera)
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
    public static void drawScaleGizmo(GL4 gl, ScaleGizmo gizmo, Camera camera)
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
    public static void drawInfinitePlaneGizmo(GL4 gl, InfinitePlaneGizmo gizmo,
                                              Camera camera)
    {
        if ( gl == null || gizmo == null || camera == null ) {
            return;
        }
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        InfinitePlaneGizmo3DPainter.paint(list, gizmo, camera);
        drawWithDepthTest(gl, list, camera);
    }

    /**
    Draws the axes of a reference frame gizmo in a square area of the
    surface, with its lower left corner at the given position, without the
    depth test (its labels are drawn as a `Gizmo2DDrawList`, see
    `ReferenceFrameGizmo2DPainter.paintLabels`). The OpenGL viewport is
    restored.
    @param gl OpenGL context
    @param gizmo gizmo to draw
    @param cameraRotation rotation of the camera that views the gizmo, as
    given by `Camera.getRotation()`
    @param pixelStartX horizontal position, in pixels of the surface, of the
    lower left corner of the area of the gizmo
    @param pixelStartY vertical position, in pixels of the surface, of the
    lower left corner of the area of the gizmo
    */
    public static void drawReferenceFrameGizmo(GL4 gl, ReferenceFrameGizmo gizmo,
                                               Matrix4x4d cameraRotation,
                                               int pixelStartX, int pixelStartY)
    {
        if ( gl == null || gizmo == null || cameraRotation == null ||
             !gizmo.isVisible() ) {
            return;
        }
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        int[] previousViewport = new int[4];
        int size = gizmo.getSizeInPixels();

        ReferenceFrameGizmo3DPainter.paint(list, gizmo, cameraRotation);
        gl.glGetIntegerv(GL4.GL_VIEWPORT, previousViewport, 0);
        gl.glViewport(pixelStartX, pixelStartY, size, size);
        gl.glDisable(GL4.GL_DEPTH_TEST);
        // The primitives are already in the canonical space of the gizmo
        draw(gl, list, Matrix4x4d.identityMatrix());
        gl.glViewport(previousViewport[0], previousViewport[1],
            previousViewport[2], previousViewport[3]);
        gl.glEnable(GL4.GL_DEPTH_TEST);
    }

    /**
    Deletes the OpenGL resources of the renderers this class uses.
    PRE: the OpenGL context that created them is current.
    @param gl OpenGL context
    */
    public static void dispose(GL4 gl)
    {
        Jogl4LineRenderer.release(gl);
        Jogl4ColoredPrimitiveRenderer.release(gl);
    }
}
