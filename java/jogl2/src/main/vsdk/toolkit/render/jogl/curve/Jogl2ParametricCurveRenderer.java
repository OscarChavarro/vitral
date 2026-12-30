package vsdk.toolkit.render.jogl.curve;

import java.util.ArrayList;

// JOGL classes
import com.jogamp.opengl.GL2;
import com.jogamp.opengl.glu.GLU;
import com.jogamp.opengl.glu.GLUtessellator;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.curve.ParametricCurve;

import vsdk.toolkit.render.ParametricCurvePainter;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.Jogl2GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl2Renderer;
import vsdk.toolkit.render.jogl._JoglPolygonTesselatorRoutines;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo3DDrawListRenderer;

public class Jogl2ParametricCurveRenderer extends Jogl2Renderer {
    private static GLU glu;
    private static _JoglPolygonTesselatorRoutines tesselatorProcessor;

    static {
        tesselatorProcessor = null;
    }

    /**
    Draws the polylines of the curve (see `ParametricCurvePainter`), unlit,
    in the given color.
    */
    static public void draw(GL2 gl, ParametricCurve curve,
                            Camera c, RendererConfiguration q,
                            ColorRgb color) {
        Gizmo3DDrawList lines = new Gizmo3DDrawList();

        ParametricCurvePainter.paintPolylines(lines, curve, color);
        if ( !lines.getPrimitives().isEmpty() ) {
            Jogl2Gizmo3DDrawListRenderer.drawWithCurrentMatrices(gl, lines);
        }
        if ( q.isBoundingVolumeSet() ) {
            Jogl2GeometryRenderer.drawMinMaxBox(gl, curve, q);
        }
        if ( q.isSelectionCornersSet() ) {
            Jogl2GeometryRenderer.drawSelectionCorners(gl, curve, q);
        }
    }

    static public void draw(GL2 gl, ParametricCurve curve,
                            Camera c, RendererConfiguration q) {
        draw(gl, curve, c, q, q.getWireColor());
    }

    static public void drawControlPointsCurve(GL2 gl,
                                              ParametricCurve curve) {
        drawControlPointsCurve(gl, curve,
            ParametricCurvePainter.CONTROL_LINE_COLOR,
            ParametricCurvePainter.CONTROL_CENTER_POINT_COLOR,
            ParametricCurvePainter.CONTROL_TANGENT_POINT_COLOR);
    }

    /**
    Draws the control points of the curve (see
    `ParametricCurvePainter.paintControlPoints`).
    */
    static public void drawControlPointsCurve(GL2 gl,
                                              ParametricCurve curve,
                                              ColorRgb colorLine,
                                              ColorRgb colorCenterPoint,
                                              ColorRgb colorTangPoint) {
        Gizmo3DDrawList lines = new Gizmo3DDrawList();

        ParametricCurvePainter.paintControlPoints(lines, curve, colorLine,
            colorCenterPoint, colorTangPoint);
        Jogl2Gizmo3DDrawListRenderer.drawWithCurrentMatrices(gl, lines);
    }

    /**
    Draws a cross at the first point of each element of the list (see
    `ParametricCurvePainter.paintPointCrosses`).
    */
    static public void drawPoints(GL2 gl, ArrayList<Vector3Dd[]> pts) {
        Gizmo3DDrawList lines = new Gizmo3DDrawList();

        ParametricCurvePainter.paintPointCrosses(lines, pts);
        Jogl2Gizmo3DDrawListRenderer.drawWithCurrentMatrices(gl, lines);
    }

    /**
    Fills the interior of a planar curve: the contours of
    `ParametricCurvePainter.calculateInteriorContours` go to the GLU
    polygon tessellator.
    */
    public static void
    drawTesselatedCurveInterior(GL2 gl, ParametricCurve curve)
    {
        if ( tesselatorProcessor == null ) {
            tesselatorProcessor =
                new _JoglPolygonTesselatorRoutines(gl, glu);
        }

        GLUtessellator tesselator = GLU.gluNewTess();
        GLU.gluTessCallback(tesselator,
           GLU.GLU_TESS_VERTEX, tesselatorProcessor);
        GLU.gluTessCallback(tesselator,
           GLU.GLU_TESS_BEGIN, tesselatorProcessor);
        GLU.gluTessCallback(tesselator,
           GLU.GLU_TESS_END, tesselatorProcessor);
        GLU.gluTessCallback(tesselator,
           GLU.GLU_TESS_ERROR, tesselatorProcessor);

        GLU.gluTessBeginPolygon(tesselator, null);
        for ( ArrayList<Vector3Dd> contour :
              ParametricCurvePainter.calculateInteriorContours(curve) ) {
            GLU.gluTessBeginContour(tesselator);
            for ( Vector3Dd v : contour ) {
                // GLU keeps the array until the polygon ends
                double[] xyz = new double[] { v.x(), v.y(), v.z() };
                GLU.gluTessVertex(tesselator, xyz, 0, xyz);
            }
            GLU.gluTessEndContour(tesselator);
        }
        GLU.gluTessEndPolygon(tesselator);
        GLU.gluDeleteTess(tesselator);
    }
}
