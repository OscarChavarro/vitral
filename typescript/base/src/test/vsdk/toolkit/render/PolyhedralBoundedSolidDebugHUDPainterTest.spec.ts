// Port of java/base/src/test/vsdk/toolkit/render/PolyhedralBoundedSolidDebugHUDPainterTest.java
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidDebugHUDPainter } from "vsdk/toolkit/render/PolyhedralBoundedSolidDebugHUDPainter.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";

const SIZE = 400;
const FONT_SIZE = 12;

function createCamera(): Camera {
    const camera = new Camera();

    camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
    camera.updateViewportResize(SIZE, SIZE);
    camera.setPosition(new Vector3Dd(5, 0, 0));
    camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
    camera.updateVectors();
    return camera;
}

function createCube(): PolyhedralBoundedSolid {
    return new Box(new Vector3Dd(1, 1, 1)).exportToPolyhedralBoundedSolid();
}

/**
@return the index of the face whose vertices are all at the front (x = 0.5)
*/
function findFrontFace(solid: PolyhedralBoundedSolid): number {
    for (let i = 0; i < solid.getPolygonsList().size(); i++) {
        const face = solid.getPolygonsList().get(i)!;
        const start = face.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;
        let he = start;
        let front = true;

        do {
            front = front && he.getStartingVertex()!.getPosition().x() > 0.25;
            he = he.next();
        } while (he !== start);
        if (front) {
            return i;
        }
    }
    return -1;
}

/**
Exercises the labels of the debugger of solids: a unit cube seen from the
front, along the x axis, so its front face (x = 0.5) hides the back one.
*/
describe("PolyhedralBoundedSolidDebugHUDPainterTest", () => {
    it("given_cubeSeenFromTheFront_when_vertexLabelsPainted_then_onlyTheFrontVerticesAreListed", () => {
        // 1. Arrange
        const solid = createCube();
        const list = new Gizmo2DDrawList();
        const frontIds = new Set<string>();
        const labelledIds = new Set<string>();

        for (let i = 0; i < solid.getVerticesList().size(); i++) {
            const v = solid.getVerticesList().get(i)!;
            if (v.getPosition().x() > 0.25) {
                frontIds.add(String(v.getId()));
            }
        }

        // Action
        PolyhedralBoundedSolidDebugHUDPainter.paintDebugVertexLabels(
            list,
            solid,
            createCamera(),
            SIZE,
            SIZE,
            FONT_SIZE,
        );

        // Assert
        // Each back vertex projects near a front one, and shares its label
        expect(list.getPrimitivesInDrawingOrder()).toHaveLength(4);
        for (const label of list.getPrimitivesInDrawingOrder()) {
            expect(label.getKind()).toBe(Gizmo2DDrawList.Kind.LABEL);
            expect(label.getColor().equals(PolyhedralBoundedSolidDebugHUDPainter.VERTEX_LABEL_COLOR)).toBe(true);
            expect(label.getFontSize()).toBe(FONT_SIZE);
            labelledIds.add(label.getText()!);
        }
        expect(labelledIds).toEqual(frontIds);
    });

    it("given_frontFace_when_faceLabelPainted_then_isItsIdAtTheCenterOfTheViewport", () => {
        // 1. Arrange
        const solid = createCube();
        const list = new Gizmo2DDrawList();
        const none = new Gizmo2DDrawList();
        const faceIndex = findFrontFace(solid);

        // Action
        PolyhedralBoundedSolidDebugHUDPainter.paintSelectedFaceLabel(
            list,
            solid,
            faceIndex,
            createCamera(),
            SIZE,
            SIZE,
            FONT_SIZE,
        );
        PolyhedralBoundedSolidDebugHUDPainter.paintSelectedFaceLabel(
            none,
            solid,
            solid.getPolygonsList().size(),
            createCamera(),
            SIZE,
            SIZE,
            FONT_SIZE,
        );

        // Assert
        expect(faceIndex).toBeGreaterThanOrEqual(0);
        expect(list.getPrimitivesInDrawingOrder()).toHaveLength(1);
        const label = list.getPrimitivesInDrawingOrder()[0]!;
        expect(label.getText()).toBe(String(solid.getPolygonsList().get(faceIndex)!.getId()));
        expect(label.getColor().equals(PolyhedralBoundedSolidDebugHUDPainter.FACE_LABEL_COLOR)).toBe(true);
        expect(label.getX(0)).toBe(SIZE / 2.0);
        expect(label.getY(0)).toBe(SIZE / 2.0);
        expect(none.isEmpty()).toBe(true);
    });
});
