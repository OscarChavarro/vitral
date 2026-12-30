// Port of java/base/src/test/vsdk/toolkit/render/gizmo/RotateGizmo3DPainterTest.java
import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { RotateGizmo } from "vsdk/toolkit/gui/gizmo/RotateGizmo.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";
import { RotateGizmo2DPainter } from "vsdk/toolkit/render/gizmo/RotateGizmo2DPainter.js";
import { RotateGizmo3DPainter } from "vsdk/toolkit/render/gizmo/RotateGizmo3DPainter.js";
import { GizmoPainterFixtures } from "./GizmoPainterFixtures.js";

/**
Exercises the primitives of the rotate gizmo, shared by its OpenGL and 2D
presentations, and the label of its arc.
*/
describe("RotateGizmo3DPainterTest", () => {
    function createGizmo(): RotateGizmo {
        const gizmo = new RotateGizmo(GizmoPainterFixtures.createCamera());

        gizmo.setTransformationMatrix(new Matrix4x4d());
        return gizmo;
    }

    function setArc(gizmo: RotateGizmo): void {
        gizmo.setArc(2, new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0), JavaMath.toRadians(10), JavaMath.toRadians(45));
    }

    it("given_gizmoWithoutArc_when_painted_then_hasOnlyOpaqueRings", () => {
        // 1. Arrange
        const gizmo = createGizmo();
        const list = new Gizmo3DDrawList();
        let strips = 1;

        for (let ring = 0; ring < RotateGizmo.RING_COUNT; ring++) {
            strips += gizmo.buildRingStrips(ring).length;
        }

        // Action
        RotateGizmo3DPainter.paint(list, gizmo);

        // Assert
        expect(list.hasTranslucentPrimitives()).toBe(false);
        expect(GizmoPainterFixtures.count(list, Gizmo3DDrawList.Kind.TRIANGLE_STRIP, false)).toBe(strips);
        const cameraRing = list.getPrimitives()[list.getPrimitives().length - 1]!;
        expect(cameraRing.getColor(0).equals(gizmo.getCameraRingColor())).toBe(true);
    });

    it("given_gizmoWithArc_when_painted_then_theArcIsATranslucentFan", () => {
        // 1. Arrange
        const gizmo = createGizmo();
        const list = new Gizmo3DDrawList();

        setArc(gizmo);

        // Action
        RotateGizmo3DPainter.paint(list, gizmo);

        // Assert
        const arc = list.getPrimitives()[list.getPrimitives().length - 1]!;
        expect(arc.getKind()).toBe(Gizmo3DDrawList.Kind.TRIANGLE_FAN);
        expect(arc.getOpacity()).toBe(RotateGizmo3DPainter.ARC_OPACITY);
        expect(arc.getNumberOfVertices()).toBe(gizmo.buildArcFan().length);
        expect(arc.getColor(0).equals(gizmo.getArcColor())).toBe(true);
    });

    it("given_gizmoWithArc_when_arcLabelPainted_then_hasOneCenteredLabelWithTheAngle", () => {
        // 1. Arrange
        const gizmo = createGizmo();
        const withoutArc = new Gizmo2DDrawList();
        const withArc = new Gizmo2DDrawList();

        // Action
        RotateGizmo2DPainter.paintArcLabel(
            withoutArc,
            gizmo,
            GizmoPainterFixtures.createCamera(),
            GizmoPainterFixtures.createScaler(),
        );
        setArc(gizmo);
        RotateGizmo2DPainter.paintArcLabel(
            withArc,
            gizmo,
            GizmoPainterFixtures.createCamera(),
            GizmoPainterFixtures.createScaler(),
        );

        // Assert
        expect(withoutArc.isEmpty()).toBe(true);
        expect(withArc.getPrimitivesInDrawingOrder()).toHaveLength(1);
        const label = withArc.getPrimitivesInDrawingOrder()[0]!;
        expect(label.getText()!.startsWith("45")).toBe(true);
        expect(label.getAlignment()).toBe(Gizmo2DDrawList.Alignment.CENTER);
    });
});
