import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math.js";
import { Vector3Dd } from "vsdk/toolkit/common/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { CameraControllerOrbiter } from "vsdk/toolkit/gui/CameraControllerOrbiter.js";
import { KeyEvent } from "vsdk/toolkit/gui/KeyEvent.js";
import { MouseEvent } from "vsdk/toolkit/gui/MouseEvent.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/gui/CameraControllerOrbiterTest.java`.
The keys, the drags and the wheel of the camera controller that orbits the
camera around a point of interest. The default camera is at (0, -5, 1),
looks along +y with +z up, and the point of interest is the origin; the
arrow tests move it to (0, -5, 0), where it looks at the point (opposite
arrows undo each other only for a camera that looks at the point).
*/
describe("CameraControllerOrbiterTest", () => {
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

    function assertVector(actual: Vector3Dd, x: number, y: number, z: number): void {
        closeTo(actual.x(), x, EPSILON);
        closeTo(actual.y(), y, EPSILON);
        closeTo(actual.z(), z, EPSILON);
    }

    it("given_leftAndRightArrows_when_pressed_then_orbitAroundUpLookingAtThePoint", () => {
        // 1. Arrange
        const camera = new Camera();
        camera.setPosition(new Vector3Dd(0, -5, 0));
        const controller = new CameraControllerOrbiter(camera);
        const s = Math.sin(JavaMath.toRadians(5));
        const c = Math.cos(JavaMath.toRadians(5));

        // Action
        const left = controller.processKeyPressedEvent(key(KeyEvent.KEY_LEFT));

        // Assert
        expect(left).toBe(true);
        assertVector(camera.getPosition(), 5 * s, -5 * c, 0);
        assertVector(camera.getFocusedPosition(), 0, 0, 0);

        // Action
        const right = controller.processKeyPressedEvent(key(KeyEvent.KEY_RIGHT));

        // Assert
        expect(right).toBe(true);
        assertVector(camera.getPosition(), 0, -5, 0);
        assertVector(controller.getPointOfInterest(), 0, 0, 0);
    });

    it("given_upAndDownArrows_when_pressed_then_orbitAroundLeftAxis", () => {
        // 1. Arrange
        const camera = new Camera();
        camera.setPosition(new Vector3Dd(0, -5, 0));
        const controller = new CameraControllerOrbiter(camera);
        const s = Math.sin(JavaMath.toRadians(5));
        const c = Math.cos(JavaMath.toRadians(5));

        // Action
        const up = controller.processKeyPressedEvent(key(KeyEvent.KEY_UP));

        // Assert
        expect(up).toBe(true);
        assertVector(camera.getPosition(), 0, -5 * c, -5 * s);
        assertVector(camera.getFocusedPosition(), 0, 0, 0);

        // Action
        const down = controller.processKeyPressedEvent(key(KeyEvent.KEY_DOWN));

        // Assert
        expect(down).toBe(true);
        assertVector(camera.getPosition(), 0, -5, 0);
    });

    it("given_cameraAtThePointOfInterest_when_orbiting_then_reportsNoChange", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerOrbiter(camera);
        controller.setPointOfInterest(camera.getPosition());
        controller.processMousePressedEvent(mouse(10, 10, 0));

        // Action
        const byKey = controller.processKeyPressedEvent(key(KeyEvent.KEY_LEFT));
        const drag = controller.processMouseDraggedEvent(
            mouse(15, 10, MouseEvent.BUTTON1_DOWN_MASK));

        // Assert
        expect(byKey).toBe(false);
        expect(drag).toBe(false);
        assertVector(camera.getPosition(), 0, -5, 1);
        assertVector(camera.getFront(), 0, 1, 0);
    });

    it("given_leftButtonDrag_when_dragging_then_orbitsAgainstTheHorizontalChange", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerOrbiter(camera);
        controller.processMousePressedEvent(mouse(10, 10, 0));

        // Action
        const orbited = controller.processMouseDraggedEvent(
            mouse(15, 10, MouseEvent.BUTTON1_DOWN_MASK));

        // Assert
        expect(orbited).toBe(true);
        assertVector(camera.getPosition(), -5 * Math.sin(0.05), -5 * Math.cos(0.05), 1);
        assertVector(camera.getFocusedPosition(), 0, 0, 0);
    });

    it("given_translationKeys_when_pressed_then_movePointOfInterestToTheFocus", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerOrbiter(camera);
        controller.setDeltaMovement(2);

        // Action
        const moved = controller.processKeyPressedEvent(key(KeyEvent.KEY_x));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_Y));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_Z));

        // Assert
        expect(moved).toBe(true);
        expect(controller.getDeltaMovement()).toBe(2);
        assertVector(camera.getPosition(), -2, -3, 3);
        assertVector(controller.getPointOfInterest(), -2, 7, 3);

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_X));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_y));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_z));

        // Assert
        assertVector(camera.getPosition(), 0, -5, 1);
        assertVector(controller.getPointOfInterest(), 0, 5, 1);
    });

    it("given_pointsOfInterest_when_setAndRead_then_areCopiesAndNullIsTheOrigin", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerOrbiter(camera);

        // Action
        controller.setPointOfInterest(new Vector3Dd(1, 2, 3));
        const point = controller.getPointOfInterest();
        controller.setPointOfInterest(null);

        // Assert
        assertVector(point, 1, 2, 3);
        assertVector(controller.getPointOfInterest(), 0, 0, 0);
    });

    it("given_rollViewVolumeAndOtherKeys_when_pressed_then_keepThePointOfInterest", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerOrbiter(camera);

        // Action / Assert
        expect(controller.processKeyPressedEvent(key(KeyEvent.KEY_S))).toBe(true);
        assertVector(camera.getFront(), 0, 1, 0);
        closeTo(camera.getUp().z(), Math.cos(JavaMath.toRadians(5)), EPSILON);
        expect(controller.processKeyPressedEvent(key(KeyEvent.KEY_s))).toBe(true);
        assertVector(camera.getUp(), 0, 0, 1);

        expect(controller.processKeyPressedEvent(key(KeyEvent.KEY_p))).toBe(true);
        expect(controller.processKeyPressedEvent(key(KeyEvent.KEY_a))).toBe(true);
        closeTo(camera.getOrthogonalZoom(), 2, EPSILON);
        expect(controller.processKeyPressedEvent(key(KeyEvent.KEY_N))).toBe(true);
        closeTo(camera.getNearPlaneDistance(), 0.06, EPSILON);

        expect(controller.processKeyPressedEvent(key(KeyEvent.KEY_i))).toBe(false);
        expect(controller.processKeyPressedEvent(key(KeyEvent.KEY_F1))).toBe(false);
        expect(controller.processKeyReleasedEvent(key(KeyEvent.KEY_x))).toBe(false);
        assertVector(camera.getPosition(), 0, -5, 1);
        assertVector(controller.getPointOfInterest(), 0, 0, 0);
    });

    it("given_wheelClicks_when_rolled_then_widenOrNarrowFovAndZoom", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerOrbiter(camera);

        // Action / Assert
        expect(controller.processMouseWheelEvent(wheel(1))).toBe(true);
        closeTo(camera.getFov(), 65, EPSILON);
        expect(controller.processMouseWheelEvent(wheel(0))).toBe(false);
        camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        controller.processMouseWheelEvent(wheel(-2));
        closeTo(camera.getOrthogonalZoom(), 4, EPSILON);
    });

    it("given_middleAndRightButtonDrags_when_dragging_then_onlyMovingMovesThePoint", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerOrbiter(camera);
        controller.processMousePressedEvent(mouse(10, 10, 0));

        // Action
        const moved = controller.processMouseDraggedEvent(
            mouse(14, 13, MouseEvent.BUTTON2_DOWN_MASK));

        // Assert
        expect(moved).toBe(true);
        assertVector(camera.getPosition(), 0.2, -5, 0.85);
        assertVector(controller.getPointOfInterest(), 0.2, 5, 0.85);

        // Action
        const advanced = controller.processMouseDraggedEvent(
            mouse(14, 14, MouseEvent.BUTTON3_DOWN_MASK));
        const withoutButton = controller.processMouseDraggedEvent(mouse(20, 20, 0));

        // Assert
        expect(advanced).toBe(true);
        expect(withoutButton).toBe(false);
        assertVector(camera.getPosition(), 0.2, -5.05, 0.85);
        assertVector(controller.getPointOfInterest(), 0.2, 5, 0.85);
    });

    it("given_otherMouseEventsAndCamera_when_processed_then_changeNothingAndSwitchCamera", () => {
        // 1. Arrange
        const first = new Camera();
        const second = new Camera();
        const controller = new CameraControllerOrbiter(first);

        // Action
        const pressed = controller.processMousePressedEvent(mouse(1, 1, 0));
        const released = controller.processMouseReleasedEvent(mouse(1, 1, 0));
        const clicked = controller.processMouseClickedEvent(mouse(1, 1, 0));
        const moved = controller.processMouseMovedEvent(mouse(2, 2, 0));
        controller.setCamera(second);

        // Assert
        expect(pressed).toBe(false);
        expect(released).toBe(false);
        expect(clicked).toBe(false);
        expect(moved).toBe(false);
        expect(controller.getCamera()).toBe(second);
    });
});
