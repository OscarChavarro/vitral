import { describe, expect, it } from "vitest";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { TranslateGizmo } from "vsdk/toolkit/gui/gizmo/TranslateGizmo.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { CameraRaySampler } from "vsdk/toolkit/environment/camera/CameraRaySampler.js";

/**
Exercises the projection of world points to viewport pixels, and its use to
give the translate gizmo a finite apparent size.
 */
describe("CameraProjectionTest", () => {
    function createOrthogonalCamera(): Camera {
        const camera = new Camera();

        camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        camera.updateViewportResize(400, 400);
        camera.setPosition(new Vector3Dd(0, -5, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 5, 0));
        camera.updateVectors();
        return camera;
    }

    it("given_orthogonalCamera_when_projectingOrigin_then_returnsViewportCenter", () => {
        // 1. Arrange
        const camera = createOrthogonalCamera();

        // Action
        const projected = camera.projectPointUsingRayMethod(new Vector3Dd(0, 0, 0));

        // Assert
        expect(projected).not.toBeNull();
        expect(Math.abs(projected!.x() - 200.0)).toBeLessThanOrEqual(1.0e-6);
        expect(Math.abs(projected!.y() - 200.0)).toBeLessThanOrEqual(1.0e-6);
    });

    it("given_orthogonalCamera_when_projectingTwoPoints_then_theyDifferInPixels", () => {
        // 1. Arrange
        const camera = createOrthogonalCamera();
        const right = camera.getLeft().multiply(-1).normalized();

        // Action
        const a = camera.projectPointUsingRayMethod(new Vector3Dd(0, 0, 0));
        const b = camera.projectPointUsingRayMethod(right);

        // Assert
        expect(Vector3Dd.distance(a!, b!)).toBeGreaterThan(1.0);
    });

    it("given_translateGizmo_when_placedInView_then_hasFiniteApparentSize", () => {
        // 1. Arrange
        const camera = createOrthogonalCamera();
        const gizmo = new TranslateGizmo(camera);

        // Action
        gizmo.setTransformationMatrix(new Matrix4x4d());

        // Assert
        expect(gizmo.getElements3dsmax().length).toBeGreaterThan(0);
        expect(Number.isFinite(gizmo.getCurrentScale())).toBe(true);
        expect(gizmo.getCurrentScale()).toBeGreaterThan(0);
    });

    it("given_perspectiveCamera_when_projectingFocusedPoint_then_returnsViewportCenter", () => {
        // 1. Arrange
        const camera = new Camera();

        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.updateViewportResize(400, 300);
        camera.setPosition(new Vector3Dd(0, -5, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
        camera.updateVectors();

        // Action
        const projected = camera.projectPoint(new Vector3Dd(0, 0, 0));

        // Assert
        expect(projected).not.toBeNull();
        expect(Math.abs(projected!.x() - 200.0)).toBeLessThanOrEqual(1.0e-6);
        expect(Math.abs(projected!.y() - 150.0)).toBeLessThanOrEqual(1.0e-6);
    });

    it("given_perspectiveCamera_when_projectingPointOutsideViewport_then_returnsNull", () => {
        // 1. Arrange
        const camera = new Camera();

        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.updateViewportResize(400, 300);
        camera.setPosition(new Vector3Dd(0, -5, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
        camera.updateVectors();

        // Action
        const projected = camera.projectPoint(new Vector3Dd(1000, 0, 0));

        // Assert
        expect(projected).toBeNull();
    });

    const PERSPECTIVE = Camera.PROJECTION_MODE_PERSPECTIVE;
    const ORTHOGONAL = Camera.PROJECTION_MODE_ORTHOGONAL;

    function createObliqueCamera(projectionMode: number): Camera {
        const camera = new Camera();

        camera.setProjectionMode(projectionMode);
        camera.setOrthogonalZoom(0.25);
        camera.setFov(70);
        camera.updateViewportResize(600, 200);
        camera.setPosition(new Vector3Dd(1, -5, 3));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(2, 1, 0));
        camera.updateVectors();
        return camera;
    }

    // The whole viewport is projected, also when it is much wider than higher
    it.each([
        [PERSPECTIVE, 1, 0, true],
        [PERSPECTIVE, 599, 198, true],
        [PERSPECTIVE, 300, 100, true],
        [PERSPECTIVE, 650, 50, false],
        [PERSPECTIVE, 50, -30, false],
        [ORTHOGONAL, 1, 0, true],
        [ORTHOGONAL, 599, 198, true],
        [ORTHOGONAL, 650, 50, false],
        [ORTHOGONAL, 50, 250, false],
    ])("projects with mode %d the points of the projector of (%d, %d)", (mode, x, y, isVisible) => {
        // 1. Arrange
        const camera = createObliqueCamera(mode);
        const ray = new CameraRaySampler(camera).generateRay(x, y);
        const point = ray.getOrigin().add(ray.getDirection().multiply(8));

        // Action
        const projected = camera.projectPoint(point);
        const projectedWithRay = camera.projectPointUsingRayMethod(point)!;

        // Assert
        // The projector of a pixel passes by its lower border
        expect(projectedWithRay.x()).toBeCloseTo(x, 6);
        expect(projectedWithRay.y()).toBeCloseTo(y + 1, 6);
        if (isVisible) {
            expect(Vector3Dd.distance(projected!, projectedWithRay)).toBeCloseTo(0, 6);
        } else {
            expect(projected).toBeNull();
        }
    });

    // A point behind the eye does not give the pixel of the opposite one
    it("does not project the points which are not in front of the camera", () => {
        // 1. Arrange
        const camera = createObliqueCamera(PERSPECTIVE);
        const behind = camera.getPosition().subtract(camera.getFront().multiply(3));

        // Action
        const projected = [
            camera.projectPoint(behind),
            camera.projectPointUsingRayMethod(behind),
            camera.projectPoint(camera.getPosition()),
            camera.projectPointUsingRayMethod(camera.getPosition()),
        ];

        // Assert
        expect(projected).toEqual([null, null, null, null]);
    });

    it("converts a pixel to the unit square", () => {
        // 1. Arrange
        const camera = createObliqueCamera(PERSPECTIVE);

        // Action
        const point = camera.convertViewportPointToUnitSquare(new Vector3Dd(150, 50, 0));

        // Assert
        expect([point.x(), point.y(), point.z()]).toEqual([-0.25, 0.25, 0]);
    });

    it("copies the name, and changes its version when cloning another camera", () => {
        // 1. Arrange
        const other = createObliqueCamera(ORTHOGONAL);
        const camera = new Camera();
        const version = camera.getModificationVersion();
        other.setName("other");

        // Action
        const copy = new Camera(other);
        camera.clone(other);

        // Assert
        expect(copy.getName()).toBe("other");
        expect(camera.getName()).toBe("other");
        expect(camera.getModificationVersion()).toBeGreaterThan(version);
    });
});
