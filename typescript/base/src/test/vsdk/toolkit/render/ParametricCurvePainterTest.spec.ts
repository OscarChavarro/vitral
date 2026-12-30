// Port of java/base/src/test/vsdk/toolkit/render/ParametricCurvePainterTest.java
import { describe, expect, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { ParametricCurve } from "vsdk/toolkit/environment/geometry/curve/ParametricCurve.js";
import { ParametricCurvePainter } from "vsdk/toolkit/render/ParametricCurvePainter.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";

const EPS = 1.0e-9;

function at(x: number, y: number): Vector3Dd[] {
    return [new Vector3Dd(x, y, 0)];
}

function countSegments(list: Gizmo3DDrawList): number {
    let count = 0;
    for (const p of list.getPrimitives()) {
        expect(p.getKind()).toBe(Gizmo3DDrawList.Kind.LINES);
        count += p.getNumberOfVertices() / 2;
    }
    return count;
}

/** Two pieces of corners: (0, 0)-(4, 0), then (10, 0)-(10, 6) */
function twoPieces(): ParametricCurve {
    const curve = new ParametricCurve();
    curve.addPoint(at(0, 0), ParametricCurve.CORNER);
    curve.addPoint(at(4, 0), ParametricCurve.CORNER);
    curve.addPoint(null, ParametricCurve.BREAK);
    curve.addPoint(at(10, 0), ParametricCurve.CORNER);
    curve.addPoint(at(10, 6), ParametricCurve.CORNER);
    return curve;
}

function expectCloseTo(actual: number, expected: number): void {
    expect(Math.abs(actual - expected)).toBeLessThanOrEqual(EPS);
}

/**
Exercises the line sets that present a parametric curve.
*/
describe("ParametricCurvePainterTest", () => {
    it("given_curveWithABreak_when_polylinesCalculated_then_onePerSegmentSkippingTheBreak", () => {
        // 1. Arrange
        const curve = twoPieces();

        // Action
        const polylines = ParametricCurvePainter.calculatePolylines(curve);

        // Assert
        expect(polylines).toHaveLength(2);
        expectCloseTo(polylines[0]![1]!.x(), 4);
        expectCloseTo(polylines[1]![0]!.x(), 10);
        expectCloseTo(polylines[1]![1]!.y(), 6);
    });

    it("given_curve_when_polylinesPainted_then_segmentsInTheColor", () => {
        // 1. Arrange
        const curve = twoPieces();
        const list = new Gizmo3DDrawList();
        const color = new ColorRgb(0.25, 0.5, 0.75);

        // Action
        ParametricCurvePainter.paintPolylines(list, curve, color);

        // Assert
        expect(countSegments(list)).toBe(2);
        expect(list.getPrimitives()[0]!.getColor(0).equals(color)).toBe(true);
    });

    it("given_curve_when_vertexCrossesPainted_then_threeSegmentsPerVertex", () => {
        // 1. Arrange
        const curve = twoPieces();
        const list = new Gizmo3DDrawList();

        // Action
        ParametricCurvePainter.paintVertexCrosses(list, curve);

        // Assert
        expect(countSegments(list)).toBe(4 * 3);
        const p = list.getPrimitives()[0]!;
        const h = 10 * ParametricCurvePainter.VERTEX_CROSS_SIZE_FACTOR;
        expectCloseTo(p.getVertex(0).x(), -h);
        expectCloseTo(p.getVertex(1).x(), h);
        expect(p.getLineWidth()).toBe(ParametricCurvePainter.VERTEX_CROSS_LINE_WIDTH);
    });

    it("given_cornerCurve_when_controlPointsPainted_then_crossesAndFirstPointMark", () => {
        // 1. Arrange
        const curve = new ParametricCurve();
        curve.addPoint(at(0, 0), ParametricCurve.CORNER);
        curve.addPoint(at(1, 0), ParametricCurve.CORNER);
        curve.addPoint(at(1, 1), ParametricCurve.CORNER);
        const list = new Gizmo3DDrawList();

        // Action
        ParametricCurvePainter.paintControlPoints(
            list,
            curve,
            ParametricCurvePainter.CONTROL_LINE_COLOR,
            ParametricCurvePainter.CONTROL_CENTER_POINT_COLOR,
            ParametricCurvePainter.CONTROL_TANGENT_POINT_COLOR,
        );

        // Assert
        // Three crosses of two segments, and the mark of four segments
        expect(countSegments(list)).toBe(3 * 2 + 4);
    });

    it("given_bezierCurve_when_controlPointsPainted_then_tangentPointsAndLines", () => {
        // 1. Arrange
        const curve = new ParametricCurve();
        curve.addPoint(
            [new Vector3Dd(0, 0, 0), new Vector3Dd(-1, 0, 0), new Vector3Dd(1, 1, 0)],
            ParametricCurve.BEZIER,
        );
        curve.addPoint(
            [new Vector3Dd(4, 0, 0), new Vector3Dd(3, 1, 0), new Vector3Dd(5, 0, 0)],
            ParametricCurve.BEZIER,
        );
        const list = new Gizmo3DDrawList();

        // Action
        ParametricCurvePainter.paintControlPoints(
            list,
            curve,
            ParametricCurvePainter.CONTROL_LINE_COLOR,
            ParametricCurvePainter.CONTROL_CENTER_POINT_COLOR,
            ParametricCurvePainter.CONTROL_TANGENT_POINT_COLOR,
        );

        // Assert
        // Per point: two crosses and a line; and the first point mark
        expect(countSegments(list)).toBe(2 * 5 + 4);
        // After the cross of the first point (vertices 0 to 3), the cross of
        // its outgoing tangent point
        const lines = list.getPrimitives()[0]!;
        expect(lines.getColor(4).equals(ParametricCurvePainter.CONTROL_TANGENT_POINT_COLOR)).toBe(true);
        expectCloseTo(lines.getVertex(4).x(), 1 + ParametricCurvePainter.CONTROL_POINT_HALF_SIZE);
    });

    it("given_closedPiecesWithABreak_when_interiorContoursCalculated_then_repeatedVerticesSkipped", () => {
        // 1. Arrange
        const curve = new ParametricCurve();
        curve.addPoint(at(0, 0), ParametricCurve.CORNER);
        curve.addPoint(at(4, 0), ParametricCurve.CORNER);
        curve.addPoint(at(4, 3), ParametricCurve.CORNER);
        curve.addPoint(at(0, 0), ParametricCurve.CORNER);
        curve.addPoint(null, ParametricCurve.BREAK);
        curve.addPoint(at(1, 1), ParametricCurve.CORNER);
        curve.addPoint(at(2, 1), ParametricCurve.CORNER);
        curve.addPoint(at(2, 2), ParametricCurve.CORNER);

        // Action
        const contours = ParametricCurvePainter.calculateInteriorContours(curve);

        // Assert
        expect(contours).toHaveLength(2);
        expect(contours[0]).toHaveLength(3);
        expect(contours[1]).toHaveLength(3);
        expectCloseTo(contours[1]![0]!.x(), 1);
        expectCloseTo(contours[1]![2]!.y(), 2);
    });
});
