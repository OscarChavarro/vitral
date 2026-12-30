import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { Intersection } from "vsdk/toolkit/environment/geometry/element/Intersection.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { Arrow } from "vsdk/toolkit/environment/geometry/volume/Arrow.js";
import { RayGizmo } from "vsdk/toolkit/gui/gizmo/RayGizmo.js";
import { Math as JavaMath } from "java/lang/Math.js";

/** Verifies that ray-gizmo thickness follows the camera view, not JOGL. */
describe("RayGizmoViewThicknessTest", () => {
    function closeTo(actual: number, expected: number, offset: number): void {
        expect(Math.abs(actual - expected)).toBeLessThanOrEqual(offset);
    }

    const EPS = 1.0e-9;

    it("perspectiveThickness_isNormalizedAgainstTheVerticalFov", () => {
        // 1. Arrange
        let camera = new Camera();
        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.setFov(60.0);

        // Action
        const firstViewThicknessScale = RayGizmo.calculateViewThicknessScale(camera);

        camera.setFov(30.0);
        const secondViewThicknessScale = RayGizmo.calculateViewThicknessScale(camera);

        // Assert
        closeTo(firstViewThicknessScale, 1.0, EPS);
        closeTo(secondViewThicknessScale, Math.tan(JavaMath.toRadians(15.0)) / Math.tan(JavaMath.toRadians(30.0)), EPS);
    });

    it("orthographicThickness_isInverseToTheZoom", () => {
        // 1. Arrange
        let camera = new Camera();
        camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        camera.setOrthogonalZoom(4.0);

        // Action
        const viewThicknessScale = RayGizmo.calculateViewThicknessScale(camera);

        // Assert
        closeTo(viewThicknessScale, 0.25, EPS);
    });

    it("normalLength_occupiesTwentyPercentOfTheVisibleHeightAtTheHitDepth", () => {
        // 1. Arrange
        let camera = new Camera();
        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.setFov(60.0);
        camera.updateViewportResize(800, 400);
        camera.setPosition(new Vector3Dd(0, 0, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 1));
        let visibleHeight = 2.0 * 10.0 * Math.tan(JavaMath.toRadians(30.0));

        // Action
        let length = RayGizmo.calculateVisibleNormalLength(camera, new Vector3Dd(0, 0, 10));

        // Assert
        closeTo(length, 0.2 * visibleHeight, EPS);
    });

    it("missingRayLength_isTwiceTheVisibleNormalLength", () => {
        // 1. Arrange
        let camera = new Camera();
        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.setFov(60.0);
        camera.setPosition(new Vector3Dd(0, 0, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 1));
        let origin = new Vector3Dd(0, 0, 10);

        // Action
        const missingRayLength = RayGizmo.calculateMissingRayLength(camera, origin);
        const visibleNormalLength = RayGizmo.calculateVisibleNormalLength(camera, origin);

        // Assert
        closeTo(missingRayLength, 2.0 * visibleNormalLength, EPS);
    });

    it("missingSceneRay_usesViewNormalizedWidthAndLength", () => {
        // 1. Arrange
        let gizmo = new RayGizmo(null, 0);
        gizmo.setRay(new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1)), 0.0);
        gizmo.acquireSnapshot();

        let camera = new Camera();
        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.setFov(30.0);

        let ray = gizmo.buildScene(camera).getSimpleBodies().get(0);
        let expected = RayGizmo.calculateViewThicknessScale(camera);

        // Action
        let missingLength = RayGizmo.calculateMissingRayLength(camera, new Vector3Dd(0, 0, 0));

        // Assert
        let rayArrow = ray.getGeometry();
        closeTo(ray.getScale().x(), expected, EPS);
        closeTo(ray.getScale().y(), expected, EPS);
        closeTo(ray.getScale().z(), 1.0, EPS);
        closeTo(rayArrow.getBaseLength(), missingLength - 1.0, EPS);
        closeTo(rayArrow.getHeadLength(), 1.0, EPS);
    });

    it("intersectingRays_keepTheSameTipLengthWhileTheirShaftsReachTheHit", () => {
        // Action
        let shortRay = buildIntersectingRayArrow(3.0);
        let longRay = buildIntersectingRayArrow(9.0);

        // Assert
        closeTo(shortRay.getHeadLength(), 1.0, EPS);
        closeTo(longRay.getHeadLength(), 1.0, EPS);
        closeTo(shortRay.getBaseLength(), 2.0, EPS);
        closeTo(longRay.getBaseLength(), 8.0, EPS);
        closeTo(
            shortRay.getHeadRadius() / shortRay.getBaseRadius(),
            longRay.getHeadRadius() / longRay.getBaseRadius(),
            EPS,
        );
    });

    function buildIntersectingRayArrow(hitDistance: number): Arrow {
        let gizmo = new RayGizmo(
            (_ray) => new Intersection(hitDistance, new Vector3Dd(0, 0, hitDistance), new Vector3Dd(0, 1, 0)),
            0,
        );
        gizmo.setRay(new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1)), 0.0);
        gizmo.acquireSnapshot();
        return gizmo.buildScene(new Camera()).getSimpleBodies().get(0).getGeometry();
    }
});
