import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math.js";
import { Vector3Dd } from "vsdk/toolkit/common/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { CameraControllerGoogleEarth } from "vsdk/toolkit/gui/CameraControllerGoogleEarth.js";
import { KeyEvent } from "vsdk/toolkit/gui/KeyEvent.js";
import { MouseEvent } from "vsdk/toolkit/gui/MouseEvent.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/gui/CameraControllerGoogleEarthTest.java`.
The camera controller that flies over the ground plane z = 0. The camera
of most tests is at (0, 0, 1000) and looks along +y with +z up.
*/
describe("CameraControllerGoogleEarthTest", () => {
    function closeTo(actual: number, expected: number, offset: number): void {
        expect(Math.abs(actual - expected)).toBeLessThanOrEqual(offset);
    }

    const EPSILON = 1.0e-9;

    function key(keycode: number): KeyEvent {
        const event = new KeyEvent();
        event.keycode = keycode;
        return event;
    }

    function mouse(x: number, y: number, modifiers: number): MouseEvent {
        const event = new MouseEvent();
        event.setX(x);
        event.setY(y);
        event.setModifiers(modifiers);
        return event;
    }

    function wheel(clicks: number): MouseEvent {
        const event = new MouseEvent();
        event.setClicks(clicks);
        return event;
    }

    function cameraAt(height: number): Camera {
        const camera = new Camera();
        camera.setPosition(new Vector3Dd(0, 0, height));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 10, height));
        return camera;
    }

    function assertVector(actual: Vector3Dd, x: number, y: number, z: number): void {
        closeTo(actual.x(), x, EPSILON);
        closeTo(actual.y(), y, EPSILON);
        closeTo(actual.z(), z, EPSILON);
    }

    it("given_wheelClicks_when_rolled_then_lowerOrRaiseByAHeightStepAndFitPlanes", () => {
        // 1. Arrange
        const camera = cameraAt(1000);
        const controller = new CameraControllerGoogleEarth(camera);

        // Action
        const lowered = controller.processMouseWheelEvent(wheel(-1));

        // Assert
        expect(lowered).toBe(true);
        closeTo(controller.getJumpStep(), 100, EPSILON);
        assertVector(camera.getPosition(), 0, 0, 900);
        assertVector(camera.getFocusedPosition(), 0, 10, 900);
        closeTo(camera.getNearPlaneDistance(), 100, EPSILON);
        closeTo(camera.getFarPlaneDistance(), 110000, EPSILON);

        // Action
        const raised = controller.processMouseWheelEvent(wheel(3));
        const still = controller.processMouseWheelEvent(wheel(0));

        // Assert
        expect(raised).toBe(true);
        expect(still).toBe(false);
        assertVector(camera.getPosition(), 0, 0, 1000);
        closeTo(camera.getNearPlaneDistance(), 90, EPSILON);
        closeTo(camera.getFarPlaneDistance(), 99000, EPSILON);
    });

    it("given_heightsAtTheLimitsOrUnderground_when_stepping_then_cameraStays", () => {
        // 1. Arrange
        const heights = [12.5, 9.5e23, 0, -5];
        const clicks = [-1, 1, -1, 1];

        for (let i = 0; i < heights.length; i++ ) {
            const camera = cameraAt(heights[i]);
            const controller = new CameraControllerGoogleEarth(camera);

            // Action
            const moved = controller.processMouseWheelEvent(wheel(clicks[i]));

            // Assert
            expect(moved).toBe(false);
            expect(camera.getPosition().z()).toBe(heights[i]);
            expect(camera.getNearPlaneDistance()).toBe(0.05);
        }

        // Action
        const camera = cameraAt(13);
        const lowered = new CameraControllerGoogleEarth(camera)
            .processKeyPressedEvent(key(KeyEvent.KEY_z));

        // Assert
        expect(lowered).toBe(true);
        closeTo(camera.getPosition().z(), CameraControllerGoogleEarth.MINIMUM_HEIGHT, EPSILON);
    });

    it("given_heightAndAxisKeys_when_pressed_then_moveByTheLastHeightStep", () => {
        // 1. Arrange
        const camera = cameraAt(1000);
        const controller = new CameraControllerGoogleEarth(camera);

        // Action
        const initialStep = controller.getJumpStep();
        const lowered = controller.processKeyPressedEvent(key(KeyEvent.KEY_z));
        const movedX = controller.processKeyPressedEvent(key(KeyEvent.KEY_x));
        const movedY = controller.processKeyPressedEvent(key(KeyEvent.KEY_Y));

        // Assert
        expect(initialStep).toBe(1.0e-17);
        expect(lowered).toBe(true);
        expect(movedX).toBe(true);
        expect(movedY).toBe(true);
        assertVector(camera.getPosition(), -100, 100, 900);
        assertVector(camera.getFocusedPosition(), -100, 110, 900);

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_X));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_y));
        const raised = controller.processKeyPressedEvent(key(KeyEvent.KEY_Z));

        // Assert
        expect(raised).toBe(true);
        assertVector(camera.getPosition(), 0, 0, 1000);
        assertVector(camera.getFocusedPosition(), 0, 10, 1000);
    });

    it("given_planeViewVolumeAndTurnKeys_when_pressed_then_changeTheCamera", () => {
        // 1. Arrange
        const camera = cameraAt(1000);
        const controller = new CameraControllerGoogleEarth(camera);
        const s = Math.sin(JavaMath.toRadians(5));
        const c = Math.cos(JavaMath.toRadians(5));

        // Action / Assert
        expect(controller.processKeyPressedEvent(key(KeyEvent.KEY_N))).toBe(true);
        closeTo(camera.getNearPlaneDistance(), 0.55, EPSILON);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_n));
        closeTo(camera.getNearPlaneDistance(), 0.05, EPSILON);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_F));
        closeTo(camera.getFarPlaneDistance(), 100.5, EPSILON);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_f));
        closeTo(camera.getFarPlaneDistance(), 100, EPSILON);
        expect(controller.processKeyPressedEvent(key(KeyEvent.KEY_A))).toBe(true);
        closeTo(camera.getFov(), 65, EPSILON);
        expect(controller.processKeyPressedEvent(key(KeyEvent.KEY_p))).toBe(true);
        expect(camera.getProjectionMode()).toBe(Camera.PROJECTION_MODE_ORTHOGONAL);

        expect(controller.processKeyPressedEvent(key(KeyEvent.KEY_RIGHT))).toBe(true);
        assertVector(camera.getFront(), s, c, 0);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_LEFT));
        expect(controller.processKeyPressedEvent(key(KeyEvent.KEY_DOWN))).toBe(true);
        assertVector(camera.getFront(), 0, c, s);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_UP));
        expect(controller.processKeyPressedEvent(key(KeyEvent.KEY_s))).toBe(true);
        assertVector(camera.getFront(), 0, 1, 0);
        closeTo(camera.getUp().z(), c, EPSILON);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_S));
        assertVector(camera.getUp(), 0, 0, 1);
        assertVector(camera.getPosition(), 0, 0, 1000);

        expect(controller.processKeyPressedEvent(key(KeyEvent.KEY_i))).toBe(false);
        expect(controller.processKeyPressedEvent(key(KeyEvent.KEY_F1))).toBe(false);
        expect(controller.processKeyReleasedEvent(key(KeyEvent.KEY_z))).toBe(false);
    });

    it("given_cameraLookingDown_when_dragging_then_groundFollowsTheMouseAndDragBackReturns", () => {
        // 1. Arrange
        const camera = new Camera();
        camera.setPosition(new Vector3Dd(0, 0, 100));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
        const controller = new CameraControllerGoogleEarth(camera);
        controller.processMousePressedEvent(mouse(160, 160, MouseEvent.BUTTON1_DOWN_MASK));

        // Action
        const dragged = controller.processMouseDraggedEvent(
            mouse(170, 165, MouseEvent.BUTTON1_DOWN_MASK));
        const moved = camera.getPosition();

        // Assert
        expect(dragged).toBe(true);
        expect(moved.z()).toBe(100);
        expect(Math.hypot(moved.x(), moved.y())).toBeGreaterThan(1);

        // Action
        controller.processMouseDraggedEvent(mouse(160, 160, MouseEvent.BUTTON1_DOWN_MASK));

        // Assert
        assertVector(camera.getPosition(), 0, 0, 100);
    });

    it("given_pixelAboveTheHorizon_when_dragging_then_cameraStays", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerGoogleEarth(camera);

        // Action
        const pressed = controller.processMousePressedEvent(mouse(160, 0, 0));
        const dragged = controller.processMouseDraggedEvent(mouse(160, 10, 0));
        const released = controller.processMouseReleasedEvent(mouse(160, 10, 0));
        const clicked = controller.processMouseClickedEvent(mouse(160, 10, 0));
        const moved = controller.processMouseMovedEvent(mouse(160, 20, 0));

        // Assert
        expect(pressed).toBe(false);
        expect(dragged).toBe(false);
        expect(released).toBe(false);
        expect(clicked).toBe(false);
        expect(moved).toBe(false);
        assertVector(camera.getPosition(), 0, -5, 1);
    });

    it("given_zoomInAndOut_when_called_then_moveWithinTheLimitsAndFitPlanes", () => {
        // 1. Arrange
        const camera = cameraAt(1000);
        const controller = new CameraControllerGoogleEarth(camera);

        // Action
        controller.zoomIn(500);
        controller.zoomIn(490);

        // Assert
        assertVector(camera.getPosition(), 0, 0, 500);
        closeTo(camera.getNearPlaneDistance(), 100, EPSILON);

        // Action
        controller.zoomOut(1.0e24);
        controller.zoomOut(500);

        // Assert
        assertVector(camera.getPosition(), 0, 0, 1000);
        assertVector(camera.getFocusedPosition(), 0, 10, 1000);
        closeTo(camera.getFarPlaneDistance(), 55000, EPSILON);

        // Action
        const other = new Camera();
        controller.setDeltaMovement(5);
        controller.setCamera(other);

        // Assert
        expect(controller.getCamera()).toBe(other);
        expect(controller.getJumpStep()).toBe(1.0e-17);
    });
});
