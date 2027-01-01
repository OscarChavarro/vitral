package vsdk.toolkit.render.jogl.curve;

import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.curve.nurbs.NurbsCurve;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.media.calligraphic.Calligraphic3DBuffer;
import vsdk.toolkit.render.ParametricCurvePainter;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.Jogl2GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl2Renderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo3DDrawListRenderer;

/**
Renders a `NurbsCurve` with the OpenGL 2 pipeline. The segments of
`NurbsCurve.exportToCalligraphic3DBuffer` are drawn, unlit, with the wire
color of the configuration, whatever its surface and wire bits are (a curve
has no surface). The bounding volume and selection corners bits are honored
as for any geometry.
*/
public class Jogl2NurbsCurveRenderer extends Jogl2Renderer {
    private Jogl2NurbsCurveRenderer() {
    }

    /**
    Draws the curve with the current matrices of OpenGL.

    @param gl OpenGL context
    @param curve curve to draw
    @param camera camera that views the curve
    @param quality bits of rendering configuration
    */
    public static void draw(GL2 gl, NurbsCurve curve, Camera camera,
                            RendererConfiguration quality)
    {
        if ( gl == null || curve == null || quality == null ) {
            return;
        }
        Gizmo3DDrawList lines = new Gizmo3DDrawList();
        Calligraphic3DBuffer segments = curve.exportToCalligraphic3DBuffer();

        for ( int i = 0; i < segments.getNumLines(); i++ ) {
            Vector3Dd[] ends = segments.get3DLine(i);
            lines.addSegment(ends[0], ends[1], quality.getWireColor(),
                ParametricCurvePainter.LINE_WIDTH, 0.0);
        }
        gl.glEnable(GL.GL_DEPTH_TEST);
        gl.glDepthFunc(GL.GL_LEQUAL);
        Jogl2Gizmo3DDrawListRenderer.drawWithCurrentMatrices(gl, lines);
        if ( quality.isBoundingVolumeSet() ) {
            Jogl2GeometryRenderer.drawMinMaxBox(gl, curve, quality);
        }
        if ( quality.isSelectionCornersSet() ) {
            Jogl2GeometryRenderer.drawSelectionCorners(gl, curve, quality);
        }
        gl.glDepthFunc(GL.GL_LESS);
    }
}
