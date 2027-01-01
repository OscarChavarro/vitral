package vsdk.toolkit.render.jogl.curve;

import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.curve.nurbs.NurbsCurve;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.media.calligraphic.Calligraphic3DBuffer;
import vsdk.toolkit.render.ParametricCurvePainter;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.Jogl4LineRenderer;
import vsdk.toolkit.render.jogl.Jogl4MinMaxRenderer;
import vsdk.toolkit.render.jogl.Jogl4Renderer;
import vsdk.toolkit.render.jogl.Jogl4SelectionCornersRenderer;

/**
Renders a `NurbsCurve` with the GL4 pipeline. The segments of
`NurbsCurve.exportToCalligraphic3DBuffer` are drawn, unlit, with the wire
color of the configuration, whatever its surface and wire bits are (a curve
has no surface). The bounding volume and selection corners bits are honored
as for any geometry.
*/
public class Jogl4NurbsCurveRenderer extends Jogl4Renderer {
    private Jogl4NurbsCurveRenderer() {
    }

    /**
    Draws the curve.

    @param gl OpenGL context
    @param curve curve to draw
    @param camera camera that views the curve
    @param quality bits of rendering configuration
    @param localTransform transformation from curve space to world space; null
    for the identity
    */
    public static void draw(
        GL4 gl,
        NurbsCurve curve,
        Camera camera,
        RendererConfiguration quality,
        Matrix4x4d localTransform)
    {
        if ( gl == null || curve == null || camera == null || quality == null ) {
            return;
        }
        Matrix4x4d local = localTransform != null ? localTransform : Matrix4x4d.identityMatrix();
        Matrix4x4d mvp = camera.calculateProjectionMatrix().multiply(local);
        Gizmo3DDrawList lines = new Gizmo3DDrawList();
        Calligraphic3DBuffer segments = curve.exportToCalligraphic3DBuffer();

        for ( int i = 0; i < segments.getNumLines(); i++ ) {
            Vector3Dd[] ends = segments.get3DLine(i);
            lines.addSegment(ends[0], ends[1], quality.getWireColor(),
                ParametricCurvePainter.LINE_WIDTH, 0.0);
        }
        gl.glEnable(GL.GL_DEPTH_TEST);
        gl.glDepthFunc(GL.GL_LEQUAL);
        Jogl4LineRenderer.drawLineList(gl, mvp, lines);
        if ( quality.isBoundingVolumeSet() ) {
            Jogl4MinMaxRenderer.draw(gl, curve, camera, local);
        }
        if ( quality.isSelectionCornersSet() ) {
            Jogl4SelectionCornersRenderer.draw(gl, curve, camera, local);
        }
        gl.glDepthFunc(GL.GL_LESS);
    }
}
