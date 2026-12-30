package vsdk.toolkit.render.jogl.gizmo;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.gui.gizmo.CameraControlGizmo;
import vsdk.toolkit.render.gizmo.CameraControlGizmo3DPainter;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.Jogl4GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl4Renderer;

/**
Renders a {@link CameraControlGizmo} (a ViewCube) as a HUD over its area of
a viewport, with the GL4 core pipeline.

The parts of the gizmo (26 boxes and the compass tube) are drawn with
`Jogl4GeometryRenderer`, lit from the HUD camera and seen through it, in a
GL viewport restricted to the area of the gizmo, with its own depth buffer
(the depth of that area is cleared). Their edges are drawn as lines from
their boundary representations (see `CameraControlGizmo3DPainter`).
An inactive gizmo is translucent: the fragments are blended with a constant
alpha (the opacity of the gizmo), as the mesh shaders of the pipeline do not
handle the opacity of materials. The labels of the faces are drawn by the
viewport window (see `CameraControlGizmo2DPainter.paintLabels`).

All the OpenGL state changed is restored.
*/
public class Jogl4CameraControlGizmoRenderer extends Jogl4Renderer {

    private Jogl4CameraControlGizmoRenderer() {
    }

    /**
    @param gl OpenGL context
    @param gizmo gizmo to draw, already placed in the viewport (see
    `CameraControlGizmo.placeInViewport`) and with its HUD camera updated
    @param viewportStartX horizontal position, in pixels of the surface, of
    the lower left corner of the viewport
    @param viewportStartY vertical position, in pixels of the surface (from
    the bottom), of the lower left corner of the viewport
    @param viewportSizeY height of the viewport, in pixels
    @param lineWidth width of the edges, in pixels
    */
    public static void draw(
        GL4 gl,
        CameraControlGizmo gizmo,
        int viewportStartX,
        int viewportStartY,
        int viewportSizeY,
        float lineWidth)
    {
        if ( gl == null || gizmo == null || !gizmo.isVisible() ) {
            return;
        }

        //-----------------------------------------------------------------
        int size = gizmo.getSizeInPixels();
        int x = viewportStartX + gizmo.getHudX();
        int y = viewportStartY + viewportSizeY - gizmo.getHudY() - size;
        int[] previousViewport = new int[4];
        boolean scissorWasEnabled = gl.glIsEnabled(GL4.GL_SCISSOR_TEST);
        boolean blendWasEnabled = gl.glIsEnabled(GL4.GL_BLEND);
        int[] previousScissor = new int[4];

        gl.glGetIntegerv(GL4.GL_VIEWPORT, previousViewport, 0);
        gl.glGetIntegerv(GL4.GL_SCISSOR_BOX, previousScissor, 0);

        // Own depth for the area of the gizmo
        gl.glEnable(GL4.GL_SCISSOR_TEST);
        gl.glScissor(x, y, size, size);
        gl.glClear(GL4.GL_DEPTH_BUFFER_BIT);
        gl.glViewport(x, y, size, size);
        gl.glEnable(GL4.GL_DEPTH_TEST);
        gl.glDisable(GL4.GL_CULL_FACE);

        double opacity = gizmo.getOpacity();
        if ( opacity < 1.0 ) {
            gl.glEnable(GL4.GL_BLEND);
            gl.glBlendColor(0.0f, 0.0f, 0.0f, (float)opacity);
            gl.glBlendFunc(GL4.GL_CONSTANT_ALPHA, GL4.GL_ONE_MINUS_CONSTANT_ALPHA);
        }

        //-----------------------------------------------------------------
        Camera hud = gizmo.getHudCamera();
        RendererConfiguration quality = CameraControlGizmo3DPainter.createPartsQuality();
        Matrix4x4d projection = hud.calculateProjectionMatrix();

        // All the surfaces first, so their depth hides the edges behind them
        for ( int p = 0; p < CameraControlGizmo.NUMBER_OF_PARTS; p++ ) {
            SimpleBody part = gizmo.getParts().get(p);
            Matrix4x4d local = new Matrix4x4d().translation(part.getPosition());

            // No lights: the pipeline uses a light at the camera
            Jogl4GeometryRenderer.draw(gl, part.getGeometry(), hud,
                (java.util.List<Light>)null,
                part.getMaterial(), quality, null, null, local);
        }
        Gizmo3DDrawList edges = new Gizmo3DDrawList();
        CameraControlGizmo3DPainter.paintEdges(edges, gizmo, lineWidth);
        Jogl4Gizmo3DDrawListRenderer.draw(gl, edges, projection);
        //-----------------------------------------------------------------
        gl.glViewport(previousViewport[0], previousViewport[1],
            previousViewport[2], previousViewport[3]);
        gl.glScissor(previousScissor[0], previousScissor[1],
            previousScissor[2], previousScissor[3]);
        if ( !scissorWasEnabled ) {
            gl.glDisable(GL4.GL_SCISSOR_TEST);
        }
        if ( opacity < 1.0 ) {
            gl.glBlendFunc(GL4.GL_SRC_ALPHA, GL4.GL_ONE_MINUS_SRC_ALPHA);
            if ( !blendWasEnabled ) {
                gl.glDisable(GL4.GL_BLEND);
            }
        }

        gl.glEnable(GL4.GL_DEPTH_TEST);
    }
}
