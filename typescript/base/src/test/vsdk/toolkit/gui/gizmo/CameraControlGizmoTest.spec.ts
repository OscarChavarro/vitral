// Port of java/base/src/test/vsdk/toolkit/gui/gizmo/CameraControlGizmoTest.java
import { describe, expect, it } from "vitest";
import { expectNear } from "../../GTestAssertions.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { Tube } from "vsdk/toolkit/environment/geometry/volume/Tube.js";
import { MouseEvent } from "vsdk/toolkit/gui/MouseEvent.js";
import { CameraControlGizmo } from "vsdk/toolkit/gui/gizmo/CameraControlGizmo.js";
import { CameraControlGizmoAnimation } from "vsdk/toolkit/gui/gizmo/CameraControlGizmoAnimation.js";
import { CameraControlGizmoInteractionTechnique } from "vsdk/toolkit/gui/gizmo/CameraControlGizmoInteractionTechnique.js";

/**
Exercises the model of the `CameraControlGizmo` (26 regions and a compass),
the views it computes, the camera animation and the mouse interaction.
*/
describe("CameraControlGizmoTest", () => {
    const EPS = 1e-6;

    /** Perspective camera at (0, -5, 0) looking at the origin (+Y), Z up. */
    function frontCamera(): Camera {
        const camera = new Camera();
        camera.setPosition(new Vector3Dd(0, -5, 0));
        camera.setRotation(CameraControlGizmo.createCameraRotation(new Vector3Dd(0, 1, 0), new Vector3Dd(0, 0, 1))!);
        camera.setFocusedPositionDirect(new Vector3Dd(0, 0, 0));
        camera.updateVectors();
        return camera;
    }

    function front(r: Matrix4x4d): Vector3Dd {
        return new Vector3Dd(r.get(0, 0), r.get(1, 0), r.get(2, 0));
    }

    function up(r: Matrix4x4d): Vector3Dd {
        return new Vector3Dd(r.get(0, 2), r.get(1, 2), r.get(2, 2));
    }

    function mouse(x: number, y: number): MouseEvent {
        const e = new MouseEvent();
        e.setX(x);
        e.setY(y);
        e.setButton(MouseEvent.BUTTON1);
        e.setModifiers(MouseEvent.BUTTON1_DOWN_MASK);
        return e;
    }

    it("given_gizmo_when_built_then_has26BoxesAndOneTubeWithExpectedKinds", () => {
        // 1. Arrange
        let faces = 0,
            edges = 0,
            corners = 0;

        // Action
        const gizmo = new CameraControlGizmo();

        // Assert
        expect(gizmo.getParts().size()).toBe(CameraControlGizmo.NUMBER_OF_PARTS);
        for (let r = 0; r < CameraControlGizmo.NUMBER_OF_CUBE_REGIONS; r++) {
            expect(gizmo.getParts().get(r).getGeometry()).toBeInstanceOf(Box);
            switch (gizmo.getRegionKind(r)) {
                case CameraControlGizmo.KIND_FACE:
                    faces++;
                    break;
                case CameraControlGizmo.KIND_EDGE:
                    edges++;
                    break;
                case CameraControlGizmo.KIND_CORNER:
                    corners++;
                    break;
                default:
                    break;
            }
        }
        expect(gizmo.getParts().get(CameraControlGizmo.COMPASS_REGION).getGeometry()).toBeInstanceOf(Tube);
        expect(faces).toBe(6);
        expect(edges).toBe(12);
        expect(corners).toBe(8);

        // Action
        const firstRegion = gizmo.findRegion(0, 0, 1);

        // Assert
        expect(gizmo.getFaceLabel(firstRegion)).toBe("TOP");

        // Action
        const secondRegion = gizmo.findRegion(0, -1, 0);

        // Assert
        expect(gizmo.getFaceLabel(secondRegion)).toBe("FRONT");

        // Action
        const regionName = gizmo.regionName(gizmo.findRegion(1, -1, 1));

        // Assert
        expect(regionName).toBe("TOP FRONT RIGHT");
    });

    it("given_frontCamera_when_centerOfGizmoPicked_then_frontFaceIsFound", () => {
        // 1. Arrange
        const gizmo = new CameraControlGizmo();
        gizmo.setCamera(frontCamera());

        // Action
        gizmo.placeInViewport(400, 80, 20, null);
        const cx = gizmo.getHudX() + Math.trunc(gizmo.getSizeInPixels() / 2);
        const cy = gizmo.getHudY() + Math.trunc(gizmo.getSizeInPixels() / 2);
        const firstPickedRegion = gizmo.pickRegion(cx, cy);
        const firstRegion = gizmo.findRegion(0, -1, 0);
        // Upper part of the square: the top edge of the front face
        const top =
            gizmo.getHudY() +
            Math.trunc(gizmo.getSizeInPixels() * (0.5 - 0.9 / (2 * CameraControlGizmo.HUD_HALF_EXTENT)));
        const topPickedRegion = gizmo.pickRegion(cx, top);
        const secondRegion = gizmo.findRegion(0, -1, 1);
        const thirdPickedRegion = gizmo.pickRegion(gizmo.getHudX() - 1, cy);

        // Assert
        expect(firstPickedRegion).toBe(firstRegion);
        expect(topPickedRegion).toBe(secondRegion);
        expect(thirdPickedRegion).toBe(CameraControlGizmo.NO_REGION);
    });

    it("given_frontView_when_topViewComputed_then_lookingDownWithFrontAtBottom", () => {
        // 1. Arrange
        const gizmo = new CameraControlGizmo();
        const camera = frontCamera();

        // Action
        const r = gizmo.calculateViewRotation(gizmo.findRegion(0, 0, 1), camera.getRotation())!;
        const actualFront = front(r);
        const actualUp = up(r);

        // Assert
        expectNear(-1, actualFront.z(), EPS);
        // What was ahead (+Y) is up on the screen
        expectNear(1, actualUp.y(), EPS);
    });

    it("given_cornerRegion_when_viewComputed_then_lookingFromCornerUpright", () => {
        // 1. Arrange
        const gizmo = new CameraControlGizmo();
        const k = 1 / Math.sqrt(3);

        // Action
        const r = gizmo.calculateViewRotation(gizmo.findRegion(1, -1, 1), frontCamera().getRotation())!;
        const firstFront = front(r);
        const secondFront = front(r);
        const thirdFront = front(r);
        const firstUp = up(r);
        const fourthFront = front(r);
        const secondUp = up(r);

        // Assert
        expectNear(-k, firstFront.x(), EPS);
        expectNear(k, secondFront.y(), EPS);
        expectNear(-k, thirdFront.z(), EPS);
        expect(firstUp.z()).toBeGreaterThan(0);
        expect(Math.abs(fourthFront.dotProduct(secondUp))).toBeLessThan(EPS);
    });

    it("given_animation_when_advanced_then_orbitsPivotAndReachesTarget", () => {
        // 1. Arrange
        const gizmo = new CameraControlGizmo();
        const camera = frontCamera();

        // Action
        const target = gizmo.calculateViewRotation(gizmo.findRegion(1, 0, 0), camera.getRotation())!;
        const animation = new CameraControlGizmoAnimation(camera, target, 1.0);

        // Assert
        expectNear(Math.PI / 2, animation.getAngle(), EPS);

        // Action
        animation.advance(0);
        animation.advance(500_000_000);

        // Assert
        // Half way: still 5 units from the pivot, turned 45 degrees
        expectNear(5, camera.getPosition().length(), EPS);
        expectNear(-Math.sqrt(0.5), camera.getFront().x(), EPS);
        expect(animation.isRunning()).toBe(true);

        // Action
        animation.advance(999_999_999);
        const actualFront = front(camera.getRotation());
        animation.advance(1_000_000_000);

        // Assert
        expectNear(-1, actualFront.x(), 1e-6);
        expect(animation.isRunning()).toBe(false);
        expectNear(5, camera.getPosition().x(), EPS);
        expectNear(0, camera.getFocusedPosition().length(), EPS);
    });

    it("given_halfTurn_when_axisAngleExtracted_then_angleIsPi", () => {
        // 1. Arrange
        const r = new Matrix4x4d().axisRotation(Math.PI, new Vector3Dd(0, 0, 1));

        // Action
        const aa = CameraControlGizmoAnimation.extractAxisAngle(r);

        // Assert
        expectNear(Math.PI, aa[3]!, EPS);
        expectNear(1, Math.abs(aa[2]!), EPS);
    });

    it("given_technique_when_clickOnFace_then_animationTurnsCameraToThatView", () => {
        // 1. Arrange
        const gizmo = new CameraControlGizmo();
        const camera = frontCamera();
        gizmo.setCamera(camera);

        // Action
        gizmo.placeInViewport(400, 0, 0, null);
        const technique = new CameraControlGizmoInteractionTechnique(gizmo);
        const cx = gizmo.getHudX() + Math.trunc(gizmo.getSizeInPixels() / 2);
        const top =
            gizmo.getHudY() +
            Math.trunc(gizmo.getSizeInPixels() * (0.5 - 0.9 / (2 * CameraControlGizmo.HUD_HALF_EXTENT)));
        const isFirstProcessed = technique.processMouseMovedEvent(mouse(cx, top));

        // Assert
        expect(isFirstProcessed).toBe(true);
        expect(gizmo.isActive()).toBe(true);

        // Action
        const isSecondProcessed = technique.processMousePressedEvent(mouse(cx, top));
        const isThirdProcessed = technique.processMouseReleasedEvent(mouse(cx, top));

        // Assert
        expect(isSecondProcessed).toBe(true);
        expect(isThirdProcessed).toBe(true);
        expect(technique.isAnimating()).toBe(true);

        // Action
        technique.advanceAnimation(0);
        technique.advanceAnimation(10_000_000_000);

        // Assert
        expect(technique.isAnimating()).toBe(false);
        // The top front edge: looking from (0, -1, 1)
        expectNear(Math.sqrt(0.5), camera.getFront().y(), EPS);
        expectNear(-Math.sqrt(0.5), camera.getFront().z(), EPS);
    });

    it("given_technique_when_draggingCube_then_cameraOrbitsKeepingUpright", () => {
        // 1. Arrange
        const gizmo = new CameraControlGizmo();
        const camera = frontCamera();
        gizmo.setCamera(camera);
        gizmo.placeInViewport(400, 0, 0, null);
        const technique = new CameraControlGizmoInteractionTechnique(gizmo);
        const cx = gizmo.getHudX() + Math.trunc(gizmo.getSizeInPixels() / 2);
        const cy = gizmo.getHudY() + Math.trunc(gizmo.getSizeInPixels() / 2);

        technique.processMousePressedEvent(mouse(cx, cy));

        // Action
        const isFirstProcessed = technique.processMouseDraggedEvent(mouse(cx + 1, cy));
        const isSecondProcessed = technique.processMouseDraggedEvent(mouse(cx + 50, cy + 30));
        technique.processMouseReleasedEvent(mouse(cx + 50, cy + 30));

        // Assert
        expect(isFirstProcessed).toBe(false);
        expect(isSecondProcessed).toBe(true);

        expect(technique.isAnimating()).toBe(false);
        expectNear(0, camera.getFocusedPosition().length(), EPS);
        expectNear(5, camera.getPosition().length(), EPS);
        // Moved down: the camera went up; moved right: it turned around Z
        expect(camera.getPosition().z()).toBeGreaterThan(0);
        expect(camera.getPosition().x()).toBeLessThan(0);
        expectNear(0, camera.getLeft().z(), EPS);
    });

    it("given_compassDrag_when_cursorMoves_then_grabbedPointStaysUnderCursor", () => {
        // 1. Arrange
        const gizmo = new CameraControlGizmo();
        const camera = frontCamera();
        // Looking from above and in front, so the compass is seen well
        camera.setRotation(CameraControlGizmo.createCameraRotation(new Vector3Dd(0, 1, -1), new Vector3Dd(0, 0, 1))!);
        camera.setPosition(new Vector3Dd(0, -5, 5));
        camera.setFocusedPositionDirect(new Vector3Dd(0, 0, 0));
        camera.updateVectors();
        gizmo.setCamera(camera);
        gizmo.placeInViewport(400, 0, 0, null);
        const technique = new CameraControlGizmoInteractionTechnique(gizmo);

        // Find a pixel over the compass, in front of the cube
        let x = -1,
            y = -1;
        const s = gizmo.getSizeInPixels();
        for (let py = s - 1; py >= 0 && x < 0; py--) {
            const px = gizmo.getHudX() + Math.trunc(s / 2);
            if (gizmo.pickRegion(px, gizmo.getHudY() + py) === CameraControlGizmo.COMPASS_REGION) {
                x = px;
                y = gizmo.getHudY() + py;
            }
        }
        const before = CameraControlGizmo.compassAngleAt(
            x - gizmo.getHudX(),
            y - gizmo.getHudY(),
            gizmo.getHudCamera(),
        );

        technique.processMousePressedEvent(mouse(x, y));
        technique.processMouseDraggedEvent(mouse(x + 20, y));
        technique.processMouseReleasedEvent(mouse(x + 20, y));

        // Action
        // With the new camera, the cursor is over the same point of the compass
        const after = CameraControlGizmo.compassAngleAt(
            x + 20 - gizmo.getHudX(),
            y - gizmo.getHudY(),
            gizmo.getHudCamera(),
        );

        // Assert
        expect(x).toBeGreaterThanOrEqual(0);
        expectNear(before, after, 1e-3);
        expectNear(-Math.sqrt(0.5), camera.getFront().z(), EPS);
    });
});
