// Port of java/base/src/test/vsdk/toolkit/gui/viewer/doom/DoomViewerPlanViewTest.java
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { DoomViewerPlanView } from "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.js";

// The plan view of boxes in a view of 400 x 200 pixels
function createCamera(): Camera {
    const camera = new Camera();
    camera.updateViewportResize(400, 200);
    return camera;
}

describe("DoomViewerPlanViewTest", () => {
    it("given_box_when_framed_then_orthogonalAndLookingDownWithTheNorthUp", () => {
        // Arrange
        const camera = createCamera();

        // Action
        DoomViewerPlanView.frame(camera, new Vector3Dd(-100, -50, -8), new Vector3Dd(300, 150, 72));

        // Assert
        expect(camera.getProjectionMode()).toBe(Camera.PROJECTION_MODE_ORTHOGONAL);
        expect(camera.getPosition().x()).toBeCloseTo(100.0, 6);
        expect(camera.getPosition().y()).toBeCloseTo(50.0, 6);
        expect(camera.getFront().z()).toBeCloseTo(-1.0, 6);
        expect(camera.getUp().y()).toBeCloseTo(1.0, 6);
        expect(camera.getLeft().x()).toBeCloseTo(-1.0, 6);
    });

    it("given_wideBox_when_framed_then_itsWidthFillsTheView", () => {
        // Arrange
        const camera = createCamera();

        // Action
        DoomViewerPlanView.frame(camera, new Vector3Dd(0, 0, 0), new Vector3Dd(1000, 100, 0));

        // Assert: the right side, at 90% of the half of the view
        camera.updateVectors();
        expect(camera.projectPoint(new Vector3Dd(1000, 50, 0))!.x()).toBeCloseTo(380.0, 6);
    });

    it("given_highBox_when_framed_then_itsHeightFillsTheView", () => {
        // Arrange
        const camera = createCamera();

        // Action
        DoomViewerPlanView.frame(camera, new Vector3Dd(0, 0, 0), new Vector3Dd(100, 1000, 0));

        // Assert
        camera.updateVectors();
        expect(camera.projectPoint(new Vector3Dd(50, 1000, 0))!.y()).toBeCloseTo(10.0, 6);
    });
});
