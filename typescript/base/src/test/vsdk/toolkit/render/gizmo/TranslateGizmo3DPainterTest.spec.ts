// Port of java/base/src/test/vsdk/toolkit/render/gizmo/TranslateGizmo3DPainterTest.java
import { describe, expect, it } from "vitest";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { Cone } from "vsdk/toolkit/environment/geometry/volume/Cone.js";
import { TranslateGizmo } from "vsdk/toolkit/gui/gizmo/TranslateGizmo.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";
import { TranslateGizmo2DPainter } from "vsdk/toolkit/render/gizmo/TranslateGizmo2DPainter.js";
import { TranslateGizmo3DPainter } from "vsdk/toolkit/render/gizmo/TranslateGizmo3DPainter.js";
import { GizmoPainterFixtures } from "./GizmoPainterFixtures.js";

/**
Exercises the primitives of the translate gizmo, shared by its OpenGL and 2D
presentations, and the labels its 2D painter adds.
*/
describe("TranslateGizmo3DPainterTest", () => {
    function createGizmo(): TranslateGizmo {
        const gizmo = new TranslateGizmo(GizmoPainterFixtures.createCamera());

        gizmo.setTransformationMatrix(new Matrix4x4d());
        return gizmo;
    }

    it("given_gizmo_when_painted_then_hasLinesConesAndPlaneHandles", () => {
        // 1. Arrange
        const gizmo = createGizmo();
        const list = new Gizmo3DDrawList();
        let lines = 0;
        let cones = 0;
        let opaqueBoxes = 0;
        let translucentBoxes = 0;

        for (const segment of gizmo.getLineSegments()) {
            if (gizmo.buildLineStrip(segment) !== null) {
                lines++;
            }
        }
        for (const element of gizmo.getElements3dsmax()) {
            if (element.getGeometry() instanceof Cone) {
                cones++;
            } else if (element.getGeometry() instanceof Box) {
                if (element.getMaterial()!.getOpacity() < 1.0) {
                    translucentBoxes++;
                } else {
                    opaqueBoxes++;
                }
            }
        }

        // Action
        TranslateGizmo3DPainter.paint(list, gizmo);

        // Assert
        expect(lines).toBeGreaterThan(0);
        expect(cones).toBe(3);
        expect(GizmoPainterFixtures.count(list, Gizmo3DDrawList.Kind.TRIANGLE_STRIP, false)).toBe(lines + opaqueBoxes);
        expect(GizmoPainterFixtures.count(list, Gizmo3DDrawList.Kind.TRIANGLE_STRIP, true)).toBe(translucentBoxes);
        // The side and the base of each cone
        expect(GizmoPainterFixtures.count(list, Gizmo3DDrawList.Kind.TRIANGLE_FAN, false)).toBe(2 * cones);
    });

    it("given_gizmo_when_painted_then_theBaseOfEachConeIsDarker", () => {
        // 1. Arrange
        const gizmo = createGizmo();
        const list = new Gizmo3DDrawList();
        const shade = TranslateGizmo3DPainter.CONE_BASE_SHADE;

        // Action
        TranslateGizmo3DPainter.paint(list, gizmo);

        // Assert
        // Fans come in pairs: the side, then the base
        let side: Gizmo3DDrawList.Primitive | null = null;
        let pairs = 0;
        for (const p of list.getPrimitives()) {
            if (p.getKind() !== Gizmo3DDrawList.Kind.TRIANGLE_FAN) {
                continue;
            }
            if (side === null) {
                side = p;
                continue;
            }
            const c = side.getColor(0);
            const base = p.getColor(0);
            expect(Math.abs(base.r() - c.r() * shade)).toBeLessThanOrEqual(1e-9);
            expect(Math.abs(base.g() - c.g() * shade)).toBeLessThanOrEqual(1e-9);
            expect(Math.abs(base.b() - c.b() * shade)).toBeLessThanOrEqual(1e-9);
            side = null;
            pairs++;
        }
        expect(pairs).toBe(3);
    });

    it("given_gizmo_when_painted2D_then_projectsTheSamePrimitivesAndThreeLabels", () => {
        // 1. Arrange
        const gizmo = createGizmo();
        const flat = new Gizmo2DDrawList();
        const labels = new Gizmo2DDrawList();

        // Action
        TranslateGizmo2DPainter.paint(
            flat,
            gizmo,
            GizmoPainterFixtures.createCamera(),
            GizmoPainterFixtures.createScaler(),
        );
        TranslateGizmo2DPainter.paintLabels(
            labels,
            gizmo,
            GizmoPainterFixtures.createCamera(),
            GizmoPainterFixtures.createScaler(),
        );

        // Assert
        expect(GizmoPainterFixtures.countLabels(flat)).toBe(3);
        expect(flat.getPrimitivesInDrawingOrder().length).toBeGreaterThan(3);
        expect(labels.getPrimitivesInDrawingOrder()).toHaveLength(3);
        expect(
            labels
                .getPrimitivesInDrawingOrder()
                .map((p) => p.getText())
                .sort(),
        ).toEqual(["X", "Y", "Z"]);
    });
});
