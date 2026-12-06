// Port of java/base/src/test/vsdk/toolkit/render/CameraVolumePainterTest.java
import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { CameraVolumePainter } from "vsdk/toolkit/render/CameraVolumePainter.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";

const EPS = 1.0e-9;

function createCamera(projectionMode: number): Camera {
    const camera = new Camera();

    camera.setProjectionMode(projectionMode);
    camera.updateViewportResize(400, 200);
    camera.setNearPlaneDistance(1);
    camera.setFarPlaneDistance(10);
    return camera;
}

function expectNear(actual: number, expected: number): void {
    expect(Math.abs(actual - expected)).toBeLessThan(EPS);
}

/**
Exercises the presentation of the viewing volume of a camera.
*/
describe("CameraVolumePainterTest", () => {
    it("given_perspectiveCamera_when_painted_then_isTheOriginAndTheVolume", () => {
        // 1. Arrange
        const camera = createCamera(Camera.PROJECTION_MODE_PERSPECTIVE);
        const list = new Gizmo3DDrawList();

        // Action
        CameraVolumePainter.paint(list, camera);

        // Assert
        expect(list.getPrimitives()).toHaveLength(2);
        const origin = list.getPrimitives()[0]!;
        const volume = list.getPrimitives()[1]!;
        expect(origin.getNumberOfVertices()).toBe(3 * 2);
        expect(origin.getLineWidth()).toBe(CameraVolumePainter.ORIGIN_LINE_WIDTH);
        expect(origin.getColor(0).distance(CameraVolumePainter.ORIGIN_COLOR)).toBe(0);
        expectNear(origin.getVertex(1).x(), CameraVolumePainter.ORIGIN_SIZE);
        // Two planes of 8 segments, and 4 edges
        expect(volume.getNumberOfVertices()).toBe((8 + 8 + 4) * 2);
        expect(volume.getLineWidth()).toBe(CameraVolumePainter.FRUSTUM_LINE_WIDTH);
        expect(volume.getColor(0).distance(CameraVolumePainter.FRUSTUM_COLOR)).toBe(0);
        // The near frame is as tall as the field of view at the near plane,
        // and as wide as the aspect of the viewport gives
        const yn = 2 * 1 * Math.tan(JavaMath.toRadians(camera.getFov()) / 2);
        const corner = volume.getVertex(0);
        expectNear(corner.x(), 1);
        expectNear(corner.y(), -yn);
        expectNear(corner.z(), -yn / 2);
        // The far plane starts after the 8 segments of the near one
        expectNear(volume.getVertex(16).x(), 10);
        expectNear(volume.getVertex(16).z(), -yn * 5);
    });

    it("given_orthogonalCamera_when_painted_then_bothPlanesHaveTheSameFrame", () => {
        // 1. Arrange
        const camera = createCamera(Camera.PROJECTION_MODE_ORTHOGONAL);
        const list = new Gizmo3DDrawList();

        // Action
        CameraVolumePainter.paint(list, camera);

        // Assert
        const volume = list.getPrimitives()[1]!;
        for (let i = 0; i < 16; i++) {
            expectNear(volume.getVertex(16 + i).y(), volume.getVertex(i).y());
            expectNear(volume.getVertex(16 + i).z(), volume.getVertex(i).z());
        }
        // Wider viewport: the frame is 1 wide and as tall as the aspect gives
        expectNear(volume.getVertex(0).y(), -0.5);
        expectNear(volume.getVertex(0).z(), -0.25);
    });
});
