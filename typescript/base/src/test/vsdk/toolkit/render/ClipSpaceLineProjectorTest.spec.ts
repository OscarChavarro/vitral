// Port of java/base/src/test/vsdk/toolkit/render/ClipSpaceLineProjectorTest.java
import { describe, expect, it } from "vitest";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { Calligraphic2DBuffer } from "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.js";
import { ClipSpaceLineProjector } from "vsdk/toolkit/render/ClipSpaceLineProjector.js";

/**
Exercises the projection of segments and points to the normalized device
coordinates of a camera.
*/
describe("ClipSpaceLineProjectorTest", () => {
    const EPS = 1.0e-6;

    function createCamera(): Camera {
        const camera = new Camera();

        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.updateViewportResize(400, 400);
        camera.setPosition(new Vector3Dd(10, 0, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
        camera.updateVectors();
        return camera;
    }

    it("given_segmentInFrontOfTheCamera_when_projected_then_isAdded", () => {
        // 1. Arrange
        const projector = new ClipSpaceLineProjector(createCamera());
        const lines = new Calligraphic2DBuffer();

        // Action
        const added = projector.addSegment(lines, new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1));

        // Assert
        expect(added).toBe(true);
        expect(lines.getNumLines()).toBe(1);
        const line = lines.get2DLine(0);
        // The origin is at the center of the image
        expect(Math.abs(line[0].x())).toBeLessThanOrEqual(EPS);
        expect(Math.abs(line[0].y())).toBeLessThanOrEqual(EPS);
        expect(line[1].y()).toBeGreaterThan(0.0);
    });

    it("given_segmentBehindTheCamera_when_projected_then_isNotAdded", () => {
        // 1. Arrange
        const projector = new ClipSpaceLineProjector(createCamera());
        const lines = new Calligraphic2DBuffer();

        // Action
        const added = projector.addSegment(
            lines,
            new Matrix4x4d().withTranslation(new Vector3Dd(20, 0, 0)),
            new Vector3Dd(0, 0, 0),
            new Vector3Dd(0, 1, 0),
        );

        // Assert
        expect(added).toBe(false);
        expect(lines.getNumLines()).toBe(0);
    });

    it("given_points_when_projected_then_onlyVisibleOnesAreAddedAsDegenerateSegments", () => {
        // 1. Arrange
        const projector = new ClipSpaceLineProjector(createCamera());
        const lines = new Calligraphic2DBuffer();

        // Action
        const visible = projector.addPoint(lines, new Vector3Dd(0, 0, 0));
        const hidden = projector.addPoint(lines, new Vector3Dd(20, 0, 0));

        // Assert
        expect(visible).toBe(true);
        expect(hidden).toBe(false);
        expect(lines.getNumLines()).toBe(1);
        const line = lines.get2DLine(0);
        expect(Vector3Dd.distance(line[0], line[1])).toBeLessThan(EPS);
    });
});
