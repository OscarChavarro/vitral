package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL2;

// VSDK classes
import vsdk.toolkit.gui.feedback.ProgressMonitor;
import vsdk.toolkit.render.feedback.ProgressMonitorPainter;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo3DDrawListRenderer;

/**
Draws a `ProgressMonitor` as the bar of `ProgressMonitorPainter`, with the
current matrices and without the depth test.
*/
public class Jogl2ProgressMonitorRenderer extends Jogl2Renderer {

    public static void draw(
        GL2 gl, ProgressMonitor monitor,
        double x0, double y0, double xSize, double ySize)
    {
        Gizmo3DDrawList bar = new Gizmo3DDrawList();

        ProgressMonitorPainter.paint(bar, monitor, x0, y0, xSize, ySize);
        gl.glPushAttrib(GL2.GL_DEPTH_BITS);
        gl.glDisable(GL2.GL_DEPTH_TEST);
        Jogl2Gizmo3DDrawListRenderer.drawWithCurrentMatrices(gl, bar);
        gl.glPopAttrib();
    }
}
