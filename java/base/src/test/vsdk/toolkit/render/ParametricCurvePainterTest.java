package vsdk.toolkit.render;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.curve.ParametricCurve;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the line sets that present a parametric curve.
*/
class ParametricCurvePainterTest
{
    private static final double EPS = 1.0e-9;

    private static Vector3Dd[] at(double x, double y)
    {
        return new Vector3Dd[] { new Vector3Dd(x, y, 0) };
    }

    private static int countSegments(Gizmo3DDrawList list)
    {
        int count = 0;
        for ( Gizmo3DDrawList.Primitive p : list.getPrimitives() ) {
            assertThat(p.getKind()).isEqualTo(Gizmo3DDrawList.Kind.LINES);
            count += p.getNumberOfVertices() / 2;
        }
        return count;
    }

    /** Two pieces of corners: (0, 0)-(4, 0), then (10, 0)-(10, 6) */
    private static ParametricCurve twoPieces()
    {
        ParametricCurve curve = new ParametricCurve();
        curve.addPoint(at(0, 0), ParametricCurve.CORNER);
        curve.addPoint(at(4, 0), ParametricCurve.CORNER);
        curve.addPoint(null, ParametricCurve.BREAK);
        curve.addPoint(at(10, 0), ParametricCurve.CORNER);
        curve.addPoint(at(10, 6), ParametricCurve.CORNER);
        return curve;
    }

    @Test
    void given_curveWithABreak_when_polylinesCalculated_then_onePerSegmentSkippingTheBreak()
    {
        // 1. Arrange
        ParametricCurve curve = twoPieces();

        // Action
        ArrayList<ArrayList<Vector3Dd>> polylines =
            ParametricCurvePainter.calculatePolylines(curve);

        // Assert
        assertThat(polylines).hasSize(2);
        assertThat(polylines.get(0).get(1).x()).isCloseTo(4, offset(EPS));
        assertThat(polylines.get(1).get(0).x()).isCloseTo(10, offset(EPS));
        assertThat(polylines.get(1).get(1).y()).isCloseTo(6, offset(EPS));
    }

    @Test
    void given_curve_when_polylinesPainted_then_segmentsInTheColor()
    {
        // 1. Arrange
        ParametricCurve curve = twoPieces();
        Gizmo3DDrawList list = new Gizmo3DDrawList();
        ColorRgb color = new ColorRgb(0.25, 0.5, 0.75);

        // Action
        ParametricCurvePainter.paintPolylines(list, curve, color);

        // Assert
        assertThat(countSegments(list)).isEqualTo(2);
        assertThat(list.getPrimitives().get(0).getColor(0)).isEqualTo(color);
    }

    @Test
    void given_curve_when_vertexCrossesPainted_then_threeSegmentsPerVertex()
    {
        // 1. Arrange
        ParametricCurve curve = twoPieces();
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        ParametricCurvePainter.paintVertexCrosses(list, curve);

        // Assert
        assertThat(countSegments(list)).isEqualTo(4 * 3);
        Gizmo3DDrawList.Primitive p = list.getPrimitives().get(0);
        double h = 10 * ParametricCurvePainter.VERTEX_CROSS_SIZE_FACTOR;
        assertThat(p.getVertex(0).x()).isCloseTo(-h, offset(EPS));
        assertThat(p.getVertex(1).x()).isCloseTo(h, offset(EPS));
        assertThat(p.getLineWidth()).isEqualTo(
            ParametricCurvePainter.VERTEX_CROSS_LINE_WIDTH);
    }

    @Test
    void given_cornerCurve_when_controlPointsPainted_then_crossesAndFirstPointMark()
    {
        // 1. Arrange
        ParametricCurve curve = new ParametricCurve();
        curve.addPoint(at(0, 0), ParametricCurve.CORNER);
        curve.addPoint(at(1, 0), ParametricCurve.CORNER);
        curve.addPoint(at(1, 1), ParametricCurve.CORNER);
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        ParametricCurvePainter.paintControlPoints(list, curve,
            ParametricCurvePainter.CONTROL_LINE_COLOR,
            ParametricCurvePainter.CONTROL_CENTER_POINT_COLOR,
            ParametricCurvePainter.CONTROL_TANGENT_POINT_COLOR);

        // Assert
        // Three crosses of two segments, and the mark of four segments
        assertThat(countSegments(list)).isEqualTo(3 * 2 + 4);
    }

    @Test
    void given_bezierCurve_when_controlPointsPainted_then_tangentPointsAndLines()
    {
        // 1. Arrange
        ParametricCurve curve = new ParametricCurve();
        curve.addPoint(new Vector3Dd[] { new Vector3Dd(0, 0, 0),
            new Vector3Dd(-1, 0, 0), new Vector3Dd(1, 1, 0) },
            ParametricCurve.BEZIER);
        curve.addPoint(new Vector3Dd[] { new Vector3Dd(4, 0, 0),
            new Vector3Dd(3, 1, 0), new Vector3Dd(5, 0, 0) },
            ParametricCurve.BEZIER);
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        ParametricCurvePainter.paintControlPoints(list, curve,
            ParametricCurvePainter.CONTROL_LINE_COLOR,
            ParametricCurvePainter.CONTROL_CENTER_POINT_COLOR,
            ParametricCurvePainter.CONTROL_TANGENT_POINT_COLOR);

        // Assert
        // Per point: two crosses and a line; and the first point mark
        assertThat(countSegments(list)).isEqualTo(2 * 5 + 4);
        // After the cross of the first point (vertices 0 to 3), the cross of
        // its outgoing tangent point
        Gizmo3DDrawList.Primitive lines = list.getPrimitives().get(0);
        assertThat(lines.getColor(4)).isEqualTo(
            ParametricCurvePainter.CONTROL_TANGENT_POINT_COLOR);
        assertThat(lines.getVertex(4).x()).isCloseTo(
            1 + ParametricCurvePainter.CONTROL_POINT_HALF_SIZE, offset(EPS));
    }

    @Test
    void given_closedPiecesWithABreak_when_interiorContoursCalculated_then_repeatedVerticesSkipped()
    {
        // 1. Arrange
        ParametricCurve curve = new ParametricCurve();
        curve.addPoint(at(0, 0), ParametricCurve.CORNER);
        curve.addPoint(at(4, 0), ParametricCurve.CORNER);
        curve.addPoint(at(4, 3), ParametricCurve.CORNER);
        curve.addPoint(at(0, 0), ParametricCurve.CORNER);
        curve.addPoint(null, ParametricCurve.BREAK);
        curve.addPoint(at(1, 1), ParametricCurve.CORNER);
        curve.addPoint(at(2, 1), ParametricCurve.CORNER);
        curve.addPoint(at(2, 2), ParametricCurve.CORNER);

        // Action
        ArrayList<ArrayList<Vector3Dd>> contours =
            ParametricCurvePainter.calculateInteriorContours(curve);

        // Assert
        assertThat(contours).hasSize(2);
        assertThat(contours.get(0)).hasSize(3);
        assertThat(contours.get(1)).hasSize(3);
        assertThat(contours.get(1).get(0).x()).isCloseTo(1, offset(EPS));
        assertThat(contours.get(1).get(2).y()).isCloseTo(2, offset(EPS));
    }
}
