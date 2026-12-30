import { describe, expect, it } from "vitest";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";

const EPSILON = 1e-12;

/** The frame is orthonormal, and up x front is left */
function expectFrame(camera: Camera): void {
    const up = camera.getUp();
    const front = camera.getFront();

    expect(up.length()).toBeCloseTo(1, 12);
    expect(front.length()).toBeCloseTo(1, 12);
    expect(Math.abs(up.dotProduct(front))).toBeLessThan(EPSILON);
    expect(Vector3Dd.distance(up.crossProduct(front), camera.getLeft())).toBeLessThan(EPSILON);
}

function expectFinite(matrix: Matrix4x4d): void {
    for (let i = 0; i < 4; i++) for (let j = 0; j < 4; j++) expect(Number.isFinite(matrix.get(i, j))).toBe(true);
}

describe("CameraTest", () => {
    it.each([
        [0, 0, 5],
        [0, 0, -5],
        [3, 0, 0],
        [0, -2, 0],
        [1, 2, 3],
        [1e-9, 0, 4],
    ])("has an orthonormal frame when it is focused on (%d, %d, %d)", (x, y, z) => {
        // 1. Arrange
        const focused = new Vector3Dd(x, y, z);
        const camera = new Camera();
        camera.setPosition(new Vector3Dd(0, 0, 0));
        camera.setUpDirect(new Vector3Dd(0, 0, 1));

        // Action
        camera.setFocusedPositionMaintainingOrthogonality(focused);

        // Assert
        expectFrame(camera);
        expect(Vector3Dd.distance(camera.getFront(), focused.normalized())).toBeLessThan(EPSILON);
    });

    // The new vector is a hint, which is made orthogonal to the front direction
    it.each([
        [0, 0, 1],
        [1, 1, 1],
        [0, 5, 0],
        [0, -5, 0],
        [-3, 1, 0],
    ])("has an orthonormal frame with the up hint (%d, %d, %d)", (x, y, z) => {
        // 1. Arrange
        const hint = new Vector3Dd(x, y, z);
        const camera = new Camera();
        camera.setPosition(new Vector3Dd(0, 0, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 2, 0));

        // Action
        camera.setUpMaintainingOrthogonality(hint);

        // Assert
        expectFrame(camera);
        expect(camera.getUp().dotProduct(hint)).toBeGreaterThanOrEqual(-EPSILON);
    });

    it("repairs parallel vectors when they are updated", () => {
        // 1. Arrange
        const camera = new Camera();
        camera.setPosition(new Vector3Dd(0, 0, 0));
        camera.setFocusedPositionDirect(new Vector3Dd(0, 0, 1));
        camera.setUpDirect(new Vector3Dd(0, 0, -3));

        // Action
        camera.updateVectors();

        // Assert
        expectFrame(camera);
        expectFinite(camera.calculateProjectionMatrix());
        expectFinite(camera.getNormalizingTransformation());
    });

    // As in a window that is minimized
    it.each([
        [0, 0],
        [0, 100],
        [100, 0],
    ])("has finite vectors with an empty viewport of %d x %d", (width, height) => {
        // 1. Arrange
        const camera = new Camera();
        camera.updateViewportResize(width, height);

        // Action
        camera.updateVectors();

        // Assert
        expectFinite(camera.getNormalizingTransformation());
        expect(camera.getRightWithScale().length()).toBeGreaterThan(0);
        expect(Number.isFinite(camera.getRightWithScale().length())).toBe(true);
    });
});
