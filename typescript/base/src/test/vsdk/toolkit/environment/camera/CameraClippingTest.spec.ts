import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera, ClippedLine3DResult } from "vsdk/toolkit/environment/camera/Camera.js";

// The camera is at the origin looking to +y, with a field of view of 90
// degrees: its view volume is |x| < 2y, |z| < y, 1 < y < 10.
function createCamera(): Camera {
    const camera = new Camera();

    camera.setPosition(new Vector3Dd(0, 0, 0));
    camera.setFov(90);
    camera.setNearPlaneDistance(1);
    camera.setFarPlaneDistance(10);
    camera.updateViewportResize(200, 100);
    return camera;
}

type Point = [number, number, number];

function clip(camera: Camera, canonic: boolean, p0: Point, p1: Point): ClippedLine3DResult {
    if (!canonic) {
        return camera.clipLineCohenSutherlandPlanes(new Vector3Dd(...p0), new Vector3Dd(...p1));
    }
    const line = camera.clipLineCohenSutherlandCanonicVolume(new Vector3Dd(...p0), new Vector3Dd(...p1));
    const inverse = camera.getNormalizingTransformation().inverse();
    return new ClippedLine3DResult(
        line.accepted(),
        inverse.multiply(line.clipped0()),
        inverse.multiply(line.clipped1()),
    );
}

function expectPoint(actual: Vector3Dd, expected: Point): void {
    expect(Vector3Dd.distance(actual, new Vector3Dd(...expected))).toBeLessThan(1e-4);
}

describe("CameraClippingTest", () => {
    it.each<[string, Point, Point, Point, Point]>([
        ["inside", [-1, 3, 0], [1, 5, 1], [-1, 3, 0], [1, 5, 1]],
        ["right", [0, 4, 0], [20, 4, 0], [0, 4, 0], [8, 4, 0]],
        ["left", [0, 4, 0], [-20, 4, 0], [0, 4, 0], [-8, 4, 0]],
        ["up", [0, 4, 0], [0, 4, 9], [0, 4, 0], [0, 4, 4]],
        ["down", [0, 4, 0], [0, 4, -9], [0, 4, 0], [0, 4, -4]],
        ["far", [0, 4, 0], [0, 50, 0], [0, 4, 0], [0, 10, 0]],
        ["near", [0, 4, 0], [0, 0, 0], [0, 4, 0], [0, 1, 0]],
        ["behind", [0, 4, 0], [0, -7, 0], [0, 4, 0], [0, 1, 0]],
        ["both sides", [-20, 4, 1], [20, 4, 1], [-8, 4, 1], [8, 4, 1]],
    ])("gives the visible segment of a line: %s", (_name, p0, p1, clipped0, clipped1) => {
        // 1. Arrange
        const camera = createCamera();

        for (const canonic of [false, true]) {
            // Action
            const line = clip(camera, canonic, p0, p1);
            const reversed = clip(camera, canonic, p1, p0);

            // Assert
            expect(line.accepted()).toBe(true);
            expectPoint(line.clipped0(), clipped0);
            expectPoint(line.clipped1(), clipped1);
            expect(reversed.accepted()).toBe(true);
            expectPoint(reversed.clipped0(), clipped1);
            expectPoint(reversed.clipped1(), clipped0);
        }
    });

    it.each<[string, Point, Point]>([
        ["right", [20, 4, 0], [30, 5, 0]],
        ["behind", [0, -4, 0], [1, -5, 0]],
        ["beyond", [0, 14, 0], [1, 15, 0]],
        ["near corner", [1, 0.5, 0], [5, 1.5, 0]],
        ["one point", [20, 4, 0], [20, 4, 0]],
    ])("does not accept an invisible line: %s", (_name, p0, p1) => {
        // 1. Arrange
        const camera = createCamera();

        for (const canonic of [false, true]) {
            // Action
            const line = clip(camera, canonic, p0, p1);

            // Assert
            expect(line.accepted()).toBe(false);
        }
    });

    // A line which leaves the view volume from its border has no visible segment
    it("does not fail with a line touching the view volume", () => {
        // 1. Arrange
        const camera = createCamera();

        // Action
        const line = camera.clipLineCohenSutherlandPlanes(new Vector3Dd(0, 10 + 5e-7, 0), new Vector3Dd(0, 20, 0));

        // Assert
        expect(line.accepted()).toBe(false);
    });

    // The transformation used to be the one previous to the changes
    it("clips with the canonic volume of a changed camera", () => {
        // 1. Arrange
        const camera = createCamera();
        camera.setPosition(new Vector3Dd(100, 0, 0));

        // Action
        const line = camera.clipLineCohenSutherlandCanonicVolume(new Vector3Dd(99, 3, 0), new Vector3Dd(101, 3, 0));

        // Assert
        expect(line.accepted()).toBe(true);
    });

    // The canonical view volume has its near plane at z = 0 and its eye at z = 1
    it.each([0.05, 1, 4])("normalizes the view volume with the near plane at %d", (near) => {
        // 1. Arrange
        const camera = createCamera();
        camera.setNearPlaneDistance(near);
        camera.updateVectors();

        // Action
        const nt = camera.getNormalizingTransformation();

        // Assert
        expectPoint(nt.multiply(new Vector3Dd(0, 0, 0)), [0, 0, 1]);
        expectPoint(nt.multiply(new Vector3Dd(2 * near, near, near)), [1, 1, 0]);
        expectPoint(nt.multiply(new Vector3Dd(-20, 10, -10)), [-10 / near, -10 / near, 1 - 10 / near]);
    });

    it("has central planes which contain their projector", () => {
        // 1. Arrange
        const camera = createCamera();
        const p = new Vector3Dd(0, 7, 0);

        // Action
        const u = camera.calculateUPlane(0);
        const v = camera.calculateVPlane(0);

        // Assert
        expect(u.pointDistance(p)).toBeCloseTo(0, 9);
        expect(v.pointDistance(p)).toBeCloseTo(0, 9);
        expect(u.pointDistance(new Vector3Dd(-3, 7, 0))).toBeCloseTo(3, 9);
        expect(v.pointDistance(new Vector3Dd(0, 7, -3))).toBeCloseTo(3, 9);
    });
});
