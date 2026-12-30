// Port of java/base/src/test/vsdk/toolkit/render/gizmo/CameraControlGizmo3DPainterTest.java
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { RendererConfiguration } from "vsdk/toolkit/environment/material/RendererConfiguration.js";
import { CameraControlGizmo } from "vsdk/toolkit/gui/gizmo/CameraControlGizmo.js";
import { CameraControlGizmo2DPainter } from "vsdk/toolkit/render/gizmo/CameraControlGizmo2DPainter.js";
import { CameraControlGizmo3DPainter } from "vsdk/toolkit/render/gizmo/CameraControlGizmo3DPainter.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";

/**
Exercises the presentation decisions of the camera control gizmo for the
renderers that draw it in 3D, and its labels.
*/
describe("CameraControlGizmo3DPainterTest", () => {
    function createGizmo(): CameraControlGizmo {
        const camera = new Camera();
        const gizmo = new CameraControlGizmo();

        camera.setPosition(new Vector3Dd(5, -5, 5));
        camera.setRotation(CameraControlGizmo.createCameraRotation(new Vector3Dd(-1, 1, -1), new Vector3Dd(0, 0, 1))!);
        camera.setFocusedPositionDirect(new Vector3Dd(0, 0, 0));
        camera.updateVectors();
        gizmo.setCamera(camera);
        gizmo.placeInViewport(400, 80, 20, null);
        return gizmo;
    }

    it("given_gizmo_when_edgesPainted_then_areOneBiasedLinePrimitiveOfTheLineColor", () => {
        // 1. Arrange
        const gizmo = createGizmo();
        const list = new Gizmo3DDrawList();
        let floats = 0;

        for (let p = 0; p < CameraControlGizmo.NUMBER_OF_PARTS; p++) {
            floats += gizmo.getEdgeSegments(p).length;
        }

        // Action
        CameraControlGizmo3DPainter.paintEdges(list, gizmo, 2.0);

        // Assert
        expect(list.getPrimitives()).toHaveLength(1);
        const edges = list.getPrimitives()[0]!;
        expect(edges.getKind()).toBe(Gizmo3DDrawList.Kind.LINES);
        expect(edges.getNumberOfVertices()).toBe(floats / 3);
        expect(edges.getLineWidth()).toBe(2.0);
        expect(edges.getDepthBias()).toBe(CameraControlGizmo3DPainter.EDGE_DEPTH_BIAS);
        expect(edges.getColor(0).equals(gizmo.getLineColor())).toBe(true);
    });

    it("given_partsQuality_when_created_then_isGouraudSurfacesOnly", () => {
        // Action
        const quality = CameraControlGizmo3DPainter.createPartsQuality();

        // Assert
        expect(quality.isSurfacesSet()).toBe(true);
        expect(quality.isWiresSet()).toBe(false);
        expect(quality.isTextureSet()).toBe(false);
        expect(quality.getShadingType()).toBe(RendererConfiguration.SHADING_TYPE_GOURAUD);
    });

    it("given_cornerView_when_labelsPainted_then_theThreeVisibleFacesAreNamed", () => {
        // 1. Arrange
        const gizmo = createGizmo();
        const list = new Gizmo2DDrawList();

        // Action
        CameraControlGizmo2DPainter.paintLabels(list, gizmo, null);

        // Assert
        expect(
            list
                .getPrimitivesInDrawingOrder()
                .map((p) => p.getText())
                .sort(),
        ).toEqual(["FRONT", "RIGHT", "TOP"]);
    });
});
