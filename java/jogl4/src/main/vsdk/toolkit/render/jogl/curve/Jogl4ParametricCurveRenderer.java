package vsdk.toolkit.render.jogl.curve;

import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.curve.ParametricCurve;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.render.ParametricCurvePainter;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.Jogl4Renderer;
import vsdk.toolkit.render.jogl.Jogl4MinMaxRenderer;
import vsdk.toolkit.render.jogl.Jogl4LineRenderer;
import vsdk.toolkit.render.jogl.Jogl4SelectionCornersRenderer;

/**
Renders a `ParametricCurve` with the GL4 pipeline. As in
`Jogl2ParametricCurveRenderer`, the polylines of `ParametricCurvePainter`
are drawn, unlit, with the wire color of the
configuration, whatever its surface and wire bits are (a curve has no
surface). The points bit shows the vertices of the polylines (see
`ParametricCurvePainter.paintVertexCrosses`), and the
bounding volume and selection corners bits are honored as for any geometry.
*/
public class Jogl4ParametricCurveRenderer extends Jogl4Renderer {
    private Jogl4ParametricCurveRenderer() {
    }

    /**
    Draws the curve with the wire color of the configuration.

    @param gl OpenGL context
    @param curve curve to draw
    @param camera camera that views the curve
    @param quality bits of rendering configuration
    @param localTransform transformation from curve space to world space; null
    for the identity
    */
    public static void draw(
        GL4 gl,
        ParametricCurve curve,
        Camera camera,
        RendererConfiguration quality,
        Matrix4x4d localTransform)
    {
        ColorRgb color = quality != null && quality.getWireColor() != null
            ? quality.getWireColor()
            : new ColorRgb(1, 1, 1);

        draw(gl, curve, camera, quality, localTransform, color);
    }

    /**
    Draws the curve.

    @param gl OpenGL context
    @param curve curve to draw
    @param camera camera that views the curve
    @param quality bits of rendering configuration
    @param localTransform transformation from curve space to world space; null
    for the identity
    @param color color of the curve
    */
    public static void draw(
        GL4 gl,
        ParametricCurve curve,
        Camera camera,
        RendererConfiguration quality,
        Matrix4x4d localTransform,
        ColorRgb color)
    {
        if ( gl == null || curve == null || camera == null || quality == null ||
             curve.getTypes() == null || curve.getTypes().size() < 2 ) {
            return;
        }
        Matrix4x4d local = localTransform != null ? localTransform : Matrix4x4d.identityMatrix();
        Matrix4x4d mvp = camera.calculateProjectionMatrix().multiply(local);
        Gizmo3DDrawList lines = new Gizmo3DDrawList();

        ParametricCurvePainter.paintPolylines(lines, curve, color);
        if ( quality.isPointsSet() ) {
            ParametricCurvePainter.paintVertexCrosses(lines, curve);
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
