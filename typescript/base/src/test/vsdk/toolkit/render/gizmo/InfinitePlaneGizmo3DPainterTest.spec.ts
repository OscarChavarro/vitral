// Port of java/base/src/test/vsdk/toolkit/render/gizmo/InfinitePlaneGizmo3DPainterTest.java
import { describe, expect, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { InfinitePlaneGizmo } from "vsdk/toolkit/gui/gizmo/InfinitePlaneGizmo.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";
import { InfinitePlaneGizmo3DPainter } from "vsdk/toolkit/render/gizmo/InfinitePlaneGizmo3DPainter.js";
import { GizmoPainterFixtures } from "./GizmoPainterFixtures.js";

/**
Exercises the primitives of the infinite plane gizmo.
*/
describe("InfinitePlaneGizmo3DPainterTest", () => {
    it("given_plane_when_painted_then_isAClosedFrameOfFourWideSegments", () => {
        // 1. Arrange
        const gizmo = new InfinitePlaneGizmo();
        const camera = GizmoPainterFixtures.createCamera();
        const list = new Gizmo3DDrawList();

        gizmo.setPlane(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1));

        // Action
        InfinitePlaneGizmo3DPainter.paint(list, gizmo, camera);

        // Assert
        expect(list.getPrimitives()).toHaveLength(1);
        const frame = list.getPrimitives()[0]!;
        const corners = gizmo.buildFrameCorners(camera)!;
        expect(frame.getKind()).toBe(Gizmo3DDrawList.Kind.LINES);
        expect(frame.getNumberOfVertices()).toBe(8);
        expect(frame.getLineWidth()).toBe(InfinitePlaneGizmo3DPainter.LINE_WIDTH);
        expect(frame.getColor(0).equals(InfinitePlaneGizmo.DEFAULT_FRAME_COLOR)).toBe(true);
        for (let i = 0; i < 4; i++) {
            expect(Vector3Dd.distance(frame.getVertex(2 * i), corners[i]!)).toBeLessThan(1e-9);
            expect(Vector3Dd.distance(frame.getVertex(2 * i + 1), corners[(i + 1) % 4]!)).toBeLessThan(1e-9);
        }
    });

    it("given_frameColorOrHiddenGizmo_when_painted_then_colorIsUsedOrNothingIsAdded", () => {
        // 1. Arrange
        const gizmo = new InfinitePlaneGizmo();
        const camera = GizmoPainterFixtures.createCamera();
        const colored = new Gizmo3DDrawList();
        const hidden = new Gizmo3DDrawList();
        const red = new ColorRgb(1, 0, 0);

        gizmo.setPlane(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1));
        gizmo.setFrameColor(red);

        // Action
        InfinitePlaneGizmo3DPainter.paint(colored, gizmo, camera);
        gizmo.setVisible(false);
        InfinitePlaneGizmo3DPainter.paint(hidden, gizmo, camera);

        // Assert
        expect(colored.getPrimitives()[0]!.getColor(0).equals(red)).toBe(true);
        expect(hidden.getPrimitives()).toHaveLength(0);
    });
});
