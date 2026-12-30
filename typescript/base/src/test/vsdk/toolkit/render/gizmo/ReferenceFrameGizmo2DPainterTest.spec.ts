// Port of java/base/src/test/vsdk/toolkit/render/gizmo/ReferenceFrameGizmo2DPainterTest.java
import { describe, expect, it } from "vitest";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { ReferenceFrameGizmo } from "vsdk/toolkit/gui/gizmo/ReferenceFrameGizmo.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";
import { ReferenceFrameGizmo2DPainter } from "vsdk/toolkit/render/gizmo/ReferenceFrameGizmo2DPainter.js";
import { ReferenceFrameGizmo3DPainter } from "vsdk/toolkit/render/gizmo/ReferenceFrameGizmo3DPainter.js";
import { GizmoPainterFixtures } from "./GizmoPainterFixtures.js";

/**
Exercises the presentations of the reference frame gizmo: its axes, the
area of the viewport they cover and the labels of its axes.
*/
describe("ReferenceFrameGizmo2DPainterTest", () => {
    const EPS = 1.0e-9;

    it("given_gizmo_when_painted3D_then_hasOneStripForEachAxis", () => {
        // 1. Arrange
        const gizmo = new ReferenceFrameGizmo();
        const list = new Gizmo3DDrawList();
        const hidden = new Gizmo3DDrawList();

        // Action
        ReferenceFrameGizmo3DPainter.paint(list, gizmo, new Matrix4x4d());
        gizmo.setVisible(false);
        ReferenceFrameGizmo3DPainter.paint(hidden, gizmo, new Matrix4x4d());

        // Assert
        expect(list.getPrimitives()).toHaveLength(ReferenceFrameGizmo.NUMBER_OF_AXES);
        for (let axis = 0; axis < ReferenceFrameGizmo.NUMBER_OF_AXES; axis++) {
            const p = list.getPrimitives()[axis]!;
            expect(p.getKind()).toBe(Gizmo3DDrawList.Kind.TRIANGLE_STRIP);
            expect(p.getColor(0).equals(gizmo.getAxisColor(axis))).toBe(true);
        }
        expect(hidden.getPrimitives()).toHaveLength(0);
    });

    it("given_gizmo_when_areaProjectionCalculated_then_itsSquareCoversTheLowerLeftCorner", () => {
        // 1. Arrange
        const gizmo = new ReferenceFrameGizmo();

        // Action
        const m = ReferenceFrameGizmo2DPainter.calculateAreaProjection(gizmo, 640, 320);

        // Assert
        const lowerLeft = m.multiply(new Vector3Dd(-1, -1, 0));
        const upperRight = m.multiply(new Vector3Dd(1, 1, 0));
        const size = gizmo.getSizeInPixels();
        expect(Math.abs(lowerLeft.x() - -1.0)).toBeLessThanOrEqual(EPS);
        expect(Math.abs(lowerLeft.y() - -1.0)).toBeLessThanOrEqual(EPS);
        expect(Math.abs(((upperRight.x() + 1) / 2) * 640 - size)).toBeLessThanOrEqual(EPS);
        expect(Math.abs(((upperRight.y() + 1) / 2) * 320 - size)).toBeLessThanOrEqual(EPS);
    });

    it("given_gizmo_when_painted2D_then_axesAreInItsAreaAndLabelsAtTheirEnds", () => {
        // 1. Arrange
        const gizmo = new ReferenceFrameGizmo();
        const list = new Gizmo2DDrawList();
        const cameraRotation = new Matrix4x4d();
        const size = gizmo.getSizeInPixels();

        // Action
        ReferenceFrameGizmo2DPainter.paint(list, gizmo, cameraRotation, 640, 480, GizmoPainterFixtures.createScaler());

        // Assert
        let labels = 0;
        const orientation = gizmo.estimateOrientation(cameraRotation);
        for (const p of list.getPrimitivesInDrawingOrder()) {
            if (p.getKind() === Gizmo2DDrawList.Kind.LABEL) {
                const axis = labels++;
                const end = orientation.multiply(gizmo.getLabelPosition(axis));
                expect(p.getText()).toBe(gizmo.getAxisLabel(axis));
                expect(Math.abs(p.getX(0) - ((end.x() + 1) * size) / 2)).toBeLessThanOrEqual(EPS);
                expect(Math.abs(p.getY(0) - (480 - ((end.y() + 1) * size) / 2))).toBeLessThanOrEqual(EPS);
                continue;
            }
            // The strips are as wide as the lines, around the axes
            const margin = gizmo.getLineWidth();
            for (let i = 0; i < p.getNumberOfVertices(); i++) {
                expect(p.getX(i)).toBeGreaterThanOrEqual(-margin);
                expect(p.getX(i)).toBeLessThanOrEqual(size + margin);
                expect(p.getY(i)).toBeGreaterThanOrEqual(480 - size - margin);
                expect(p.getY(i)).toBeLessThanOrEqual(480 + margin);
            }
        }
        expect(labels).toBe(ReferenceFrameGizmo.NUMBER_OF_AXES);
    });
});
