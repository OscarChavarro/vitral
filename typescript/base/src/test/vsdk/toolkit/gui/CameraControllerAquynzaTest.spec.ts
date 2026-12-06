import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math.js";
import { Vector3Dd } from "vsdk/toolkit/common/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { CameraControllerAquynza } from "vsdk/toolkit/gui/CameraControllerAquynza.js";
import { KeyEvent } from "vsdk/toolkit/gui/KeyEvent.js";
import { MouseEvent } from "vsdk/toolkit/gui/MouseEvent.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/gui/CameraControllerAquynzaTest.java`.
The keys, the drags and the wheel of the camera controller that flies the
camera from its own point of view. The default camera is at (0, -5, 1),
looks along +y with +z up, and its focused position is 10 units ahead.
*/
describe("CameraControllerAquynzaTest", () => {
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

    /**
    @return the angle, in degrees, between two unit vectors
    */
    function degreesBetween(a: Vector3Dd, b: Vector3Dd): number {
        const cosine = Math.max(-1, Math.min(1, a.dotProduct(b)));
        return JavaMath.toDegrees(Math.acos(cosine));
    }

    it("given_leftAndRightArrows_when_pressed_then_turnAroundUpAndUndoEachOther", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerAquynza(camera);
        const s = Math.sin(JavaMath.toRadians(5));
        const c = Math.cos(JavaMath.toRadians(5));

        // Action
        const left = controller.processKeyPressedEvent(key(KeyEvent.KEY_LEFT));

        // Assert
        expect(left).toBe(true);
        assertVector(camera.getFront(), -s, c, 0);
        assertVector(camera.getPosition(), 0, -5, 1);
        assertVector(camera.getFocusedPosition(), -10 * s, -5 + 10 * c, 1);

        // Action
        const right = controller.processKeyPressedEvent(key(KeyEvent.KEY_RIGHT));

        // Assert
        expect(right).toBe(true);
        assertVector(camera.getFront(), 0, 1, 0);
        assertVector(camera.getUp(), 0, 0, 1);
    });

    it("given_upAndDownArrows_when_pressedManyTimes_then_pitchStopsLookingStraightDownOrUp", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerAquynza(camera);

        // Action
        const up = controller.processKeyPressedEvent(key(KeyEvent.KEY_UP));

        // Assert
        expect(up).toBe(true);
        closeTo(degreesBetween(camera.getFront(), new Vector3Dd(0, 1, 0)), 5, EPSILON);
        expect(camera.getFront().z()).toBeLessThan(0);

        // Action
        for (let i = 0; i < 30; i++ ) {
            controller.processKeyPressedEvent(key(KeyEvent.KEY_UP));
        }

        // Assert
        assertVector(camera.getFront(), 0, 0, -1);

        // Action
        for (let i = 0; i < 60; i++ ) {
            controller.processKeyPressedEvent(key(KeyEvent.KEY_DOWN));
        }

        // Assert
        closeTo(camera.getFront().z(), 1, EPSILON);
    });

    it("given_fieldsOfView_when_turning_then_narrowerFieldsTurnSmallerAngles", () => {
        // 1. Arrange
        const fovs = [100, 60, 20, 10, 3];
        const degrees = [10, 5, 2.5, 1, 0.1];

        for (let i = 0; i < fovs.length; i++ ) {
            const camera = new Camera();
            camera.setFov(fovs[i]);
            const controller = new CameraControllerAquynza(camera);

            // Action
            controller.processKeyPressedEvent(key(KeyEvent.KEY_LEFT));

            // Assert
            closeTo(degreesBetween(camera.getFront(), new Vector3Dd(0, 1, 0)), degrees[i], 1.0e-6);
        }
    });

    it("given_rollKeys_when_pressed_then_rollAroundFrontAndUndoEachOther", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerAquynza(camera);

        // Action
        const rolled = controller.processKeyPressedEvent(key(KeyEvent.KEY_S));

        // Assert
        expect(rolled).toBe(true);
        assertVector(camera.getFront(), 0, 1, 0);
        closeTo(degreesBetween(camera.getUp(), new Vector3Dd(0, 0, 1)), 5, 1.0e-6);

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_s));

        // Assert
        assertVector(camera.getUp(), 0, 0, 1);
    });

    it("given_translationKeys_when_pressed_then_moveEyeAndFocusByTheDeltaMovement", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerAquynza(camera);
        controller.setDeltaMovement(2);
        const keys = [KeyEvent.KEY_x, KeyEvent.KEY_Y, KeyEvent.KEY_z];

        // Action
        for (let i = 0; i < keys.length; i++ ) {
            expect(controller.processKeyPressedEvent(key(keys[i]))).toBe(true);
        }

        // Assert
        expect(controller.getDeltaMovement()).toBe(2);
        assertVector(camera.getPosition(), -2, -3, -1);
        assertVector(camera.getFocusedPosition(), -2, 7, -1);
        assertVector(camera.getFront(), 0, 1, 0);

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_X));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_y));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_Z));

        // Assert
        assertVector(camera.getPosition(), 0, -5, 1);
        assertVector(camera.getFocusedPosition(), 0, 5, 1);
    });

    it("given_viewVolumeKeys_when_pressed_then_changeFovZoomPlanesAndProjection", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerAquynza(camera);

        // Action / Assert
        expect(controller.processKeyPressedEvent(key(KeyEvent.KEY_A))).toBe(true);
        closeTo(camera.getFov(), 65, EPSILON);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_a));
        closeTo(camera.getFov(), 60, EPSILON);
        camera.setFov(1);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_a));
        closeTo(camera.getFov(), 0.9, EPSILON);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_A));
        closeTo(camera.getFov(), 1.9, EPSILON);
        camera.setFov(175);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_A));
        closeTo(camera.getFov(), 175, EPSILON);

        controller.processKeyPressedEvent(key(KeyEvent.KEY_p));
        expect(camera.getProjectionMode()).toBe(Camera.PROJECTION_MODE_ORTHOGONAL);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_A));
        closeTo(camera.getOrthogonalZoom(), 0.5, EPSILON);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_a));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_a));
        closeTo(camera.getOrthogonalZoom(), 2, EPSILON);
        closeTo(camera.getFov(), 175, EPSILON);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_p));
        expect(camera.getProjectionMode()).toBe(Camera.PROJECTION_MODE_PERSPECTIVE);

        controller.processKeyPressedEvent(key(KeyEvent.KEY_N));
        closeTo(camera.getNearPlaneDistance(), 0.06, EPSILON);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_n));
        closeTo(camera.getNearPlaneDistance(), 0.05, EPSILON);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_F));
        closeTo(camera.getFarPlaneDistance(), 200, EPSILON);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_f));
        closeTo(camera.getFarPlaneDistance(), 100, EPSILON);
        assertVector(camera.getPosition(), 0, -5, 1);
        assertVector(camera.getFront(), 0, 1, 0);
    });

    it("given_planeDistances_when_steppedFartherAndCloser_then_followOrdersOfMagnitudeWithinLimits", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerAquynza(camera);
        const distances = [0.0005, 0.005, 0.05, 0.5, 5, 50, 500, 5000,
            50000, 500000, 5000000, 20000000];
        const farther = [0.0006, 0.006, 0.06, 0.6, 6, 60, 600, 6000,
            60000, 600000, 10000000, 10000000];
        const closer = [0.0004, 0.004, 0.04, 0.4, 4, 40, 400, 4000,
            40000, 400000, 4000000, 10000000];

        for (let i = 0; i < distances.length; i++ ) {
            // Action
            camera.setNearPlaneDistance(distances[i]);
            controller.processKeyPressedEvent(key(KeyEvent.KEY_N));
            const nearFarther = camera.getNearPlaneDistance();
            camera.setFarPlaneDistance(distances[i]);
            controller.processKeyPressedEvent(key(KeyEvent.KEY_f));
            const farCloser = camera.getFarPlaneDistance();

            // Assert
            closeTo(nearFarther, farther[i], 1.0e-9);
            closeTo(farCloser, closer[i], 1.0e-9);
        }

        // Action
        camera.setNearPlaneDistance(0.0001);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_n));

        // Assert
        closeTo(camera.getNearPlaneDistance(), 0.0001, 1.0e-12);
    });

    it("given_queryReleaseAndOtherKeys_when_processed_then_reportNoChange", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerAquynza(camera);
        const before = camera.toString();

        // Action
        const query = controller.processKeyPressedEvent(key(KeyEvent.KEY_i));
        const other = controller.processKeyPressedEvent(key(KeyEvent.KEY_F1));
        const released = controller.processKeyReleasedEvent(key(KeyEvent.KEY_x));

        // Assert
        expect(query).toBe(false);
        expect(other).toBe(false);
        expect(released).toBe(false);
        expect(camera.toString()).toBe(before);
    });

    it("given_wheelClicks_when_rolled_then_widenOrNarrowFovAndZoom", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerAquynza(camera);

        // Action / Assert
        expect(controller.processMouseWheelEvent(wheel(2))).toBe(true);
        closeTo(camera.getFov(), 70, EPSILON);
        controller.processMouseWheelEvent(wheel(-3));
        closeTo(camera.getFov(), 55, EPSILON);
        expect(controller.processMouseWheelEvent(wheel(0))).toBe(false);

        camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        controller.processMouseWheelEvent(wheel(2));
        closeTo(camera.getOrthogonalZoom(), 0.25, EPSILON);
        controller.processMouseWheelEvent(wheel(-2));
        closeTo(camera.getOrthogonalZoom(), 1, EPSILON);
        closeTo(camera.getFov(), 55, EPSILON);
    });

    it("given_middleButtonDrag_when_dragging_then_movesSidewaysAndUpWithClampedDeltas", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerAquynza(camera);
        controller.processMousePressedEvent(mouse(10, 10, 0));

        // Action
        const moved = controller.processMouseDraggedEvent(
            mouse(14, 13, MouseEvent.BUTTON2_DOWN_MASK));

        // Assert
        expect(moved).toBe(true);
        assertVector(camera.getPosition(), 0.2, -5, 0.85);
        assertVector(camera.getFocusedPosition(), 0.2, 5, 0.85);

        // Action
        controller.processMouseDraggedEvent(
            mouse(114, 13, MouseEvent.BUTTON2_DOWN_MASK));

        // Assert
        assertVector(camera.getPosition(), 0.45, -5, 0.85);
    });

    it("given_dragWithoutButtonsAndOtherMouseEvents_when_processed_then_changeNothing", () => {
        // 1. Arrange
        const camera = new Camera();
        const controller = new CameraControllerAquynza(camera);
        const before = camera.toString();

        // Action
        const pressed = controller.processMousePressedEvent(mouse(10, 10, 0));
        const dragged = controller.processMouseDraggedEvent(mouse(15, 15, 0));
        const released = controller.processMouseReleasedEvent(mouse(15, 15, 0));
        const clicked = controller.processMouseClickedEvent(mouse(15, 15, 0));
        const moved = controller.processMouseMovedEvent(mouse(20, 20, 0));

        // Assert
        expect(pressed).toBe(false);
        expect(dragged).toBe(false);
        expect(released).toBe(false);
        expect(clicked).toBe(false);
        expect(moved).toBe(false);
        expect(camera.toString()).toBe(before);
    });

    it("given_otherCamera_when_set_then_controlsIt", () => {
        // 1. Arrange
        const first = new Camera();
        const second = new Camera();
        const controller = new CameraControllerAquynza(first);

        // Action
        controller.setCamera(second);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_X));

        // Assert
        expect(controller.getCamera()).toBe(second);
        assertVector(second.getPosition(), 0.25, -5, 1);
        assertVector(first.getPosition(), 0, -5, 1);
    });
});
