import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { CameraControllerBlender } from "vsdk/toolkit/gui/camera/CameraControllerBlender.js";
import { KeyEvent } from "vsdk/toolkit/gui/KeyEvent.js";
import { MouseEvent } from "vsdk/toolkit/gui/MouseEvent.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/gui/camera/CameraControllerBlenderTest.java`.
The numeric keypad of the camera controller in the style of Blender. The
default camera is at (0, -5, 1), looks along +y with +z up and -x left.
*/
describe("CameraControllerBlenderTest", () => {
    function closeTo(actual: number, expected: number, offset: number): void {
        expect(Math.abs(actual - expected)).toBeLessThanOrEqual(offset);
    }

    const EPSILON = 1.0e-9;

    function key(keycode: number, modifierMask: number): KeyEvent {
        const event = new KeyEvent();
        event.setKeycode(keycode);
        event.setModifierMask(modifierMask);
        return event;
    }

    function mouse(x: number, y: number, modifiers: number): MouseEvent {
        const event = new MouseEvent();
        event.setX(x);
        event.setY(y);
        event.setModifiers(modifiers);
        return event;
    }

    function assertVector(actual: Vector3Dd, x: number, y: number, z: number): void {
        closeTo(actual.x(), x, EPSILON);
        closeTo(actual.y(), y, EPSILON);
        closeTo(actual.z(), z, EPSILON);
    }

    it("given_keys4And6_when_pressed_then_turnCameraAndPositionAroundZ", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerBlender(camera);
        const s = Math.sin(JavaMath.toRadians(5));
        const c = Math.cos(JavaMath.toRadians(5));

        // Action
        const turned = controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM4, 0));

        // Assert
        expect(turned).toBe(true);
        assertVector(camera.getPosition(), -5 * s, -5 * c, 1);
        assertVector(camera.getFront(), s, c, 0);
        closeTo(camera.getOrthogonalZoom(), 1 / Math.sqrt(26), EPSILON);

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM6, 0));

        // Assert
        assertVector(camera.getPosition(), 0, -5, 1);
        assertVector(camera.getFront(), 0, 1, 0);
    });

    it("given_keys8And2_when_pressed_then_turnAroundTheLeftAxis", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerBlender(camera);
        const s = Math.sin(JavaMath.toRadians(5));
        const c = Math.cos(JavaMath.toRadians(5));

        // Action
        const turned = controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM8, 0));

        // Assert
        expect(turned).toBe(true);
        assertVector(camera.getPosition(), 0, -5 * c + s, 5 * s + c);
        assertVector(camera.getFront(), 0, c, -s);

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM2, 0));

        // Assert
        assertVector(camera.getPosition(), 0, -5, 1);
        assertVector(camera.getFront(), 0, 1, 0);
    });

    it("given_controlAndArrowKeys_when_pressed_then_moveAlongLeftAndUpAxes", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerBlender(camera);
        const control = KeyEvent.MASK_CTRL;

        // Action
        const moved = controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM4, control));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM8, control));

        // Assert
        expect(moved).toBe(true);
        assertVector(camera.getPosition(), -100, -5, 101);
        assertVector(camera.getFocusedPosition(), -100, 5, 101);
        assertVector(camera.getFront(), 0, 1, 0);
        closeTo(camera.getOrthogonalZoom(), 1 / camera.getPosition().length(), EPSILON);

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM6, control));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM2, control));

        // Assert
        assertVector(camera.getPosition(), 0, -5, 1);
        assertVector(camera.getFocusedPosition(), 0, 5, 1);
    });

    it("given_plusMinusOneAndFive_when_pressed_then_advanceResetAndSwitchProjection", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerBlender(camera);

        // Action
        const advanced = controller.processKeyPressedEvent(key(KeyEvent.KEY_NUMPLUS, 0));

        // Assert
        expect(advanced).toBe(true);
        assertVector(camera.getPosition(), 0, 95, 1);
        assertVector(camera.getFocusedPosition(), 0, 105, 1);

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUMMINUS, 0));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM4, 0));
        const reset = controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM1, 0));

        // Assert
        expect(reset).toBe(true);
        assertVector(camera.getFront(), 1, 0, 0);
        assertVector(camera.getLeft(), 0, 1, 0);
        assertVector(camera.getUp(), 0, 0, 1);

        // Action
        const switched = controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM5, 0));

        // Assert
        expect(switched).toBe(true);
        expect(camera.getProjectionMode()).toBe(Camera.PROJECTION_MODE_ORTHOGONAL);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM5, 0));
        expect(camera.getProjectionMode()).toBe(Camera.PROJECTION_MODE_PERSPECTIVE);
    });

    it("given_cameraNearTheOrigin_when_aKeyIsPressed_then_orthogonalZoomIsTen", () => {
        // 1. Arrange
        const camera = new Camera();
        camera.setPosition(new Vector3Dd(0, 0, 0.05));
        const controller = new CameraControllerBlender(camera);

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM5, 0));

        // Assert
        closeTo(camera.getOrthogonalZoom(), 10, EPSILON);
    });

    it("given_otherKeysAndMouseEvents_when_processed_then_changeNothing", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerBlender(camera);
        const before = camera.toString();
        const wheel = mouse(0, 0, 0);
        wheel.setClicks(1);

        // Action
        controller.setDeltaMovement(3);
        const results = [
            controller.processKeyPressedEvent(key(KeyEvent.KEY_X, 0)),
            controller.processKeyPressedEvent(key(KeyEvent.KEY_x, 0)),
            controller.processKeyPressedEvent(key(KeyEvent.KEY_N, 0)),
            controller.processKeyReleasedEvent(key(KeyEvent.KEY_NUM4, 0)),
            controller.processMousePressedEvent(mouse(1, 1, 0)),
            controller.processMouseReleasedEvent(mouse(1, 1, 0)),
            controller.processMouseClickedEvent(mouse(1, 1, 0)),
            controller.processMouseMovedEvent(mouse(2, 2, 0)),
            controller.processMouseDraggedEvent(mouse(3, 3, MouseEvent.BUTTON1_DOWN_MASK)),
            controller.processMouseWheelEvent(wheel),
        ];

        // Assert
        for (let i = 0; i < results.length; i++) {
            expect(results[i]).toBe(false);
        }
        expect(camera.toString()).toBe(before);
        expect(controller.getCamera()).toBe(camera);

        // Action
        const other = new Camera();
        controller.setCamera(other);

        // Assert
        expect(controller.getCamera()).toBe(other);
    });
});
