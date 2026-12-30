// Port of java/base/src/test/vsdk/toolkit/render/gizmo/ScaleGizmo3DPainterTest.java
import { describe, expect, it } from "vitest";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { ScaleGizmo } from "vsdk/toolkit/gui/gizmo/ScaleGizmo.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";
import { ScaleGizmo3DPainter } from "vsdk/toolkit/render/gizmo/ScaleGizmo3DPainter.js";
import { GizmoPainterFixtures } from "./GizmoPainterFixtures.js";

/**
Exercises the primitives of the scale gizmo, shared by its OpenGL and 2D
presentations.
*/
describe("ScaleGizmo3DPainterTest", () => {
    function createGizmo(): ScaleGizmo {
        const gizmo = new ScaleGizmo(GizmoPainterFixtures.createCamera());

        gizmo.setTransformationMatrix(new Matrix4x4d());
        return gizmo;
    }

    it("given_gizmo_when_painted_then_theContourIsOneBiasedLinePrimitive", () => {
        // 1. Arrange
        const gizmo = createGizmo();
        const list = new Gizmo3DDrawList();

        // Action
        ScaleGizmo3DPainter.paint(list, gizmo);

        // Assert
        expect(list.hasTranslucentPrimitives()).toBe(false);
        expect(GizmoPainterFixtures.count(list, Gizmo3DDrawList.Kind.LINES, false)).toBe(1);
        for (const p of list.getPrimitives()) {
            if (p.getKind() === Gizmo3DDrawList.Kind.LINES) {
                expect(p.getNumberOfVertices()).toBe(2 * gizmo.buildContourSegments().length);
                expect(p.getLineWidth()).toBe(gizmo.getLineWidth());
                expect(p.getDepthBias()).toBe(ScaleGizmo3DPainter.CONTOUR_DEPTH_BIAS);
            }
        }
        expect(GizmoPainterFixtures.count(list, Gizmo3DDrawList.Kind.TRIANGLE_STRIP, false)).toBeGreaterThan(3);
    });

    it("given_selectedBand_when_painted_then_itsInteriorIsTranslucent", () => {
        // 1. Arrange
        const gizmo = createGizmo();
        const list = new Gizmo3DDrawList();

        gizmo.setPersistentSelection(ScaleGizmo.XY_GROUP);

        // Action
        ScaleGizmo3DPainter.paint(list, gizmo);

        // Assert
        expect(GizmoPainterFixtures.count(list, Gizmo3DDrawList.Kind.TRIANGLE_STRIP, true)).toBe(1);
        const band = list.getPrimitives()[list.getPrimitives().length - 1]!;
        expect(band.getOpacity()).toBe(ScaleGizmo3DPainter.HANDLE_OPACITY);
        expect(band.getColor(0).equals(ScaleGizmo.HANDLE_FILL_COLOR)).toBe(true);
    });

    it("given_selectedUniformHandle_when_painted_then_itsTrianglesAreTranslucent", () => {
        // 1. Arrange
        const gizmo = createGizmo();
        const list = new Gizmo3DDrawList();

        gizmo.setPersistentSelection(ScaleGizmo.UNIFORM_GROUP);

        // Action
        ScaleGizmo3DPainter.paint(list, gizmo);

        // Assert
        expect(GizmoPainterFixtures.count(list, Gizmo3DDrawList.Kind.TRIANGLES, true)).toBe(1);
    });
});
