// Port of java/base/src/test/vsdk/toolkit/render/gizmo/LightGizmo3DPainterTest.java
import { describe, expect, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { PointLight } from "vsdk/toolkit/environment/light/PointLight.js";
import { LightGizmoOmniBillboard } from "vsdk/toolkit/gui/gizmo/LightGizmoOmniBillboard.js";
import { LightGizmoStyle } from "vsdk/toolkit/gui/gizmo/LightGizmoStyle.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";
import { LightGizmo3DPainter } from "vsdk/toolkit/render/gizmo/LightGizmo3DPainter.js";

const EPS = 1.0e-9;
const WIDTH = 400;
const HEIGHT = 200;

function createLight(): PointLight {
    return new PointLight(new Vector3Dd(1, 2, 3), new ColorRgb(0.5, 0.25, 1));
}

function expectNear(actual: number, expected: number, eps = EPS): void {
    expect(Math.abs(actual - expected)).toBeLessThan(eps);
}

/**
Exercises the presentation of the gizmo of a light.
*/
describe("LightGizmo3DPainterTest", () => {
    it("given_lightWithoutCamera_when_painted_then_isACrossOfItsEmission", () => {
        // 1. Arrange
        const light = createLight();
        const list = new Gizmo3DDrawList();
        const d = LightGizmoOmniBillboard.calculateWorldHalfSize(null, light.getPosition(), WIDTH, HEIGHT) * 2;

        // Action
        LightGizmo3DPainter.paint(list, light, null, LightGizmoStyle.OMNI_BILLBOARD, false, WIDTH, HEIGHT, 2);

        // Assert
        expect(list.getPrimitives()).toHaveLength(1);
        const cross = list.getPrimitives()[0]!;
        expect(cross.getNumberOfVertices()).toBe(3 * 2);
        expect(cross.getLineWidth()).toBe(LightGizmo3DPainter.LINE_WIDTH);
        expect(cross.getColor(0).distance(light.getEmission())).toBe(0);
        expectNear(cross.getVertex(0).x(), 1 - d);
        expectNear(cross.getVertex(1).x(), 1 + d);
        expectNear(cross.getVertex(3).y(), 2 + d);
        expectNear(cross.getVertex(5).z(), 3 + d);
    });

    it("given_selectedLight_when_painted_then_isWiderAndOfTheSelectionColor", () => {
        // 1. Arrange
        const list = new Gizmo3DDrawList();

        // Action
        LightGizmo3DPainter.paint(list, createLight(), new Camera(), LightGizmoStyle.CROSS, true, WIDTH, HEIGHT, 1);

        // Assert
        const cross = list.getPrimitives()[0]!;
        expect(cross.getNumberOfVertices()).toBe(3 * 2);
        expect(cross.getLineWidth()).toBe(LightGizmo3DPainter.SELECTED_LINE_WIDTH);
        expect(cross.getColor(0).distance(LightGizmo3DPainter.SELECTED_COLOR)).toBe(0);
    });

    it("given_cameraAndBillboardStyle_when_painted_then_isThePatternFacingTheCamera", () => {
        // 1. Arrange
        const light = createLight();
        const camera = new Camera();
        const list = new Gizmo3DDrawList();
        const lines = LightGizmoOmniBillboard.createLinePattern().getNumLines();

        // Action
        LightGizmo3DPainter.paint(list, light, camera, LightGizmoStyle.OMNI_BILLBOARD, false, WIDTH, HEIGHT, 1);

        // Assert
        const pattern = list.getPrimitives()[0]!;
        expect(pattern.getNumberOfVertices()).toBe(lines * 2);
        const front = camera.getFront().normalized();
        for (let i = 0; i < pattern.getNumberOfVertices(); i++) {
            const v = pattern.getVertex(i).subtract(light.getPosition());
            expectNear(v.dotProduct(front), 0, 1.0e-6);
        }
    });

    it("given_center_when_crossPainted_then_threeAxisSegmentsOfTheHalfSize", () => {
        // 1. Arrange
        const list = new Gizmo3DDrawList();
        const color = new ColorRgb(0.2, 0.4, 0.6);

        // Action
        LightGizmo3DPainter.paintCross(list, new Vector3Dd(1, 2, 3), 0.1, color, LightGizmo3DPainter.LINE_WIDTH);

        // Assert
        const lines = list.getPrimitives()[0]!;
        expect(lines.getNumberOfVertices()).toBe(6);
        expectNear(lines.getVertex(0).x(), 0.9);
        expectNear(lines.getVertex(3).y(), 2.1);
        expectNear(lines.getVertex(4).z(), 2.9);
        expect(lines.getColor(5).equals(color)).toBe(true);
        expect(lines.getLineWidth()).toBe(LightGizmo3DPainter.LINE_WIDTH);
    });
});
