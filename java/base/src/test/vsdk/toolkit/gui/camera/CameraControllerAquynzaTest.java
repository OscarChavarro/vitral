package vsdk.toolkit.gui.camera;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The keys, the drags and the wheel of the camera controller that flies the
camera from its own point of view. The default camera is at (0, -5, 1),
looks along +y with +z up, and its focused position is 10 units ahead.
*/
class CameraControllerAquynzaTest
{
    private static final double EPSILON = 1.0e-9;

    private static KeyEvent key(int keycode)
    {
        KeyEvent event = new KeyEvent();
        event.setKeycode(keycode);
        return event;
    }

    private static MouseEvent mouse(int x, int y, int modifiers)
    {
        MouseEvent event = new MouseEvent();
        event.setX(x);
        event.setY(y);
        event.setModifiers(modifiers);
        return event;
    }

    private static MouseEvent wheel(int clicks)
    {
        MouseEvent event = new MouseEvent();
        event.setClicks(clicks);
        return event;
    }

    private static void assertVector(Vector3Dd actual, double x, double y, double z)
    {
        assertThat(actual.x()).isCloseTo(x, within(EPSILON));
        assertThat(actual.y()).isCloseTo(y, within(EPSILON));
        assertThat(actual.z()).isCloseTo(z, within(EPSILON));
    }

    /**
    @return the angle, in degrees, between two unit vectors
    */
    private static double degreesBetween(Vector3Dd a, Vector3Dd b)
    {
        double cosine = Math.max(-1, Math.min(1, a.dotProduct(b)));
        return Math.toDegrees(Math.acos(cosine));
    }

    @Test
    void given_leftAndRightArrows_when_pressed_then_turnAroundUpAndUndoEachOther()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerAquynza controller = new CameraControllerAquynza(camera);
        double s = Math.sin(Math.toRadians(5));
        double c = Math.cos(Math.toRadians(5));

        // Action
        boolean left = controller.processKeyPressedEvent(key(KeyEvent.KEY_LEFT));

        // Assert
        assertThat(left).isTrue();
        assertVector(camera.getFront(), -s, c, 0);
        assertVector(camera.getPosition(), 0, -5, 1);
        assertVector(camera.getFocusedPosition(), -10 * s, -5 + 10 * c, 1);

        // Action
        boolean right = controller.processKeyPressedEvent(key(KeyEvent.KEY_RIGHT));

        // Assert
        assertThat(right).isTrue();
        assertVector(camera.getFront(), 0, 1, 0);
        assertVector(camera.getUp(), 0, 0, 1);
    }

    @Test
    void given_upAndDownArrows_when_pressedManyTimes_then_pitchStopsLookingStraightDownOrUp()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerAquynza controller = new CameraControllerAquynza(camera);

        // Action
        boolean up = controller.processKeyPressedEvent(key(KeyEvent.KEY_UP));

        // Assert
        assertThat(up).isTrue();
        assertThat(degreesBetween(camera.getFront(), new Vector3Dd(0, 1, 0)))
            .isCloseTo(5, within(EPSILON));
        assertThat(camera.getFront().z()).isNegative();

        // Action
        for ( int i = 0; i < 30; i++ ) {
            controller.processKeyPressedEvent(key(KeyEvent.KEY_UP));
        }

        // Assert
        assertVector(camera.getFront(), 0, 0, -1);

        // Action
        for ( int i = 0; i < 60; i++ ) {
            controller.processKeyPressedEvent(key(KeyEvent.KEY_DOWN));
        }

        // Assert
        assertThat(camera.getFront().z()).isCloseTo(1, within(EPSILON));
    }

    @Test
    void given_fieldsOfView_when_turning_then_narrowerFieldsTurnSmallerAngles()
    {
        // 1. Arrange
        double[] fovs = {100, 60, 20, 10, 3};
        double[] degrees = {10, 5, 2.5, 1, 0.1};

        for ( int i = 0; i < fovs.length; i++ ) {
            Camera camera = new Camera();
            camera.setFov(fovs[i]);
            CameraControllerAquynza controller = new CameraControllerAquynza(camera);

            // Action
            controller.processKeyPressedEvent(key(KeyEvent.KEY_LEFT));

            // Assert
            assertThat(degreesBetween(camera.getFront(), new Vector3Dd(0, 1, 0)))
                .isCloseTo(degrees[i], within(1.0e-6));
        }
    }

    @Test
    void given_rollKeys_when_pressed_then_rollAroundFrontAndUndoEachOther()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerAquynza controller = new CameraControllerAquynza(camera);

        // Action
        boolean rolled = controller.processKeyPressedEvent(key(KeyEvent.KEY_S));

        // Assert
        assertThat(rolled).isTrue();
        assertVector(camera.getFront(), 0, 1, 0);
        assertThat(degreesBetween(camera.getUp(), new Vector3Dd(0, 0, 1)))
            .isCloseTo(5, within(1.0e-6));

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_s));

        // Assert
        assertVector(camera.getUp(), 0, 0, 1);
    }

    @Test
    void given_translationKeys_when_pressed_then_moveEyeAndFocusByTheDeltaMovement()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerAquynza controller = new CameraControllerAquynza(camera);
        controller.setDeltaMovement(2);
        int[] keys = {KeyEvent.KEY_x, KeyEvent.KEY_Y, KeyEvent.KEY_z};

        // Action
        for ( int i = 0; i < keys.length; i++ ) {
            assertThat(controller.processKeyPressedEvent(key(keys[i]))).isTrue();
        }

        // Assert
        assertThat(controller.getDeltaMovement()).isEqualTo(2);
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
    }

    @Test
    void given_viewVolumeKeys_when_pressed_then_changeFovZoomPlanesAndProjection()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerAquynza controller = new CameraControllerAquynza(camera);

        // Action / Assert
        assertThat(controller.processKeyPressedEvent(key(KeyEvent.KEY_A))).isTrue();
        assertThat(camera.getFov()).isCloseTo(65, within(EPSILON));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_a));
        assertThat(camera.getFov()).isCloseTo(60, within(EPSILON));
        camera.setFov(1);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_a));
        assertThat(camera.getFov()).isCloseTo(0.9, within(EPSILON));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_A));
        assertThat(camera.getFov()).isCloseTo(1.9, within(EPSILON));
        camera.setFov(175);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_A));
        assertThat(camera.getFov()).isCloseTo(175, within(EPSILON));

        controller.processKeyPressedEvent(key(KeyEvent.KEY_p));
        assertThat(camera.getProjectionMode()).isEqualTo(Camera.PROJECTION_MODE_ORTHOGONAL);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_A));
        assertThat(camera.getOrthogonalZoom()).isCloseTo(0.5, within(EPSILON));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_a));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_a));
        assertThat(camera.getOrthogonalZoom()).isCloseTo(2, within(EPSILON));
        assertThat(camera.getFov()).isCloseTo(175, within(EPSILON));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_p));
        assertThat(camera.getProjectionMode()).isEqualTo(Camera.PROJECTION_MODE_PERSPECTIVE);

        controller.processKeyPressedEvent(key(KeyEvent.KEY_N));
        assertThat(camera.getNearPlaneDistance()).isCloseTo(0.06, within(EPSILON));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_n));
        assertThat(camera.getNearPlaneDistance()).isCloseTo(0.05, within(EPSILON));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_F));
        assertThat(camera.getFarPlaneDistance()).isCloseTo(200, within(EPSILON));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_f));
        assertThat(camera.getFarPlaneDistance()).isCloseTo(100, within(EPSILON));
        assertVector(camera.getPosition(), 0, -5, 1);
        assertVector(camera.getFront(), 0, 1, 0);
    }

    @Test
    void given_planeDistances_when_steppedFartherAndCloser_then_followOrdersOfMagnitudeWithinLimits()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerAquynza controller = new CameraControllerAquynza(camera);
        double[] distances = {0.0005, 0.005, 0.05, 0.5, 5, 50, 500, 5000,
            50000, 500000, 5000000, 20000000};
        double[] farther = {0.0006, 0.006, 0.06, 0.6, 6, 60, 600, 6000,
            60000, 600000, 10000000, 10000000};
        double[] closer = {0.0004, 0.004, 0.04, 0.4, 4, 40, 400, 4000,
            40000, 400000, 4000000, 10000000};

        for ( int i = 0; i < distances.length; i++ ) {
            // Action
            camera.setNearPlaneDistance(distances[i]);
            controller.processKeyPressedEvent(key(KeyEvent.KEY_N));
            double nearFarther = camera.getNearPlaneDistance();
            camera.setFarPlaneDistance(distances[i]);
            controller.processKeyPressedEvent(key(KeyEvent.KEY_f));
            double farCloser = camera.getFarPlaneDistance();

            // Assert
            assertThat(nearFarther).isCloseTo(farther[i], within(1.0e-9));
            assertThat(farCloser).isCloseTo(closer[i], within(1.0e-9));
        }

        // Action
        camera.setNearPlaneDistance(0.0001);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_n));

        // Assert
        assertThat(camera.getNearPlaneDistance()).isCloseTo(0.0001, within(1.0e-12));
    }

    @Test
    void given_queryReleaseAndOtherKeys_when_processed_then_reportNoChange()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerAquynza controller = new CameraControllerAquynza(camera);
        String before = camera.toString();

        // Action
        boolean query = controller.processKeyPressedEvent(key(KeyEvent.KEY_i));
        boolean other = controller.processKeyPressedEvent(key(KeyEvent.KEY_F1));
        boolean released = controller.processKeyReleasedEvent(key(KeyEvent.KEY_x));

        // Assert
        assertThat(query).isFalse();
        assertThat(other).isFalse();
        assertThat(released).isFalse();
        assertThat(camera.toString()).isEqualTo(before);
    }

    @Test
    void given_wheelClicks_when_rolled_then_widenOrNarrowFovAndZoom()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerAquynza controller = new CameraControllerAquynza(camera);

        // Action / Assert
        assertThat(controller.processMouseWheelEvent(wheel(2))).isTrue();
        assertThat(camera.getFov()).isCloseTo(70, within(EPSILON));
        controller.processMouseWheelEvent(wheel(-3));
        assertThat(camera.getFov()).isCloseTo(55, within(EPSILON));
        assertThat(controller.processMouseWheelEvent(wheel(0))).isFalse();

        camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        controller.processMouseWheelEvent(wheel(2));
        assertThat(camera.getOrthogonalZoom()).isCloseTo(0.25, within(EPSILON));
        controller.processMouseWheelEvent(wheel(-2));
        assertThat(camera.getOrthogonalZoom()).isCloseTo(1, within(EPSILON));
        assertThat(camera.getFov()).isCloseTo(55, within(EPSILON));
    }

    @Test
    void given_middleButtonDrag_when_dragging_then_movesSidewaysAndUpWithClampedDeltas()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerAquynza controller = new CameraControllerAquynza(camera);
        controller.processMousePressedEvent(mouse(10, 10, 0));

        // Action
        boolean moved = controller.processMouseDraggedEvent(
            mouse(14, 13, MouseEvent.BUTTON2_DOWN_MASK));

        // Assert
        assertThat(moved).isTrue();
        assertVector(camera.getPosition(), 0.2, -5, 0.85);
        assertVector(camera.getFocusedPosition(), 0.2, 5, 0.85);

        // Action
        controller.processMouseDraggedEvent(
            mouse(114, 13, MouseEvent.BUTTON2_DOWN_MASK));

        // Assert
        assertVector(camera.getPosition(), 0.45, -5, 0.85);
    }

    @Test
    void given_dragWithoutButtonsAndOtherMouseEvents_when_processed_then_changeNothing()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerAquynza controller = new CameraControllerAquynza(camera);
        String before = camera.toString();

        // Action
        boolean pressed = controller.processMousePressedEvent(mouse(10, 10, 0));
        boolean dragged = controller.processMouseDraggedEvent(mouse(15, 15, 0));
        boolean released = controller.processMouseReleasedEvent(mouse(15, 15, 0));
        boolean clicked = controller.processMouseClickedEvent(mouse(15, 15, 0));
        boolean moved = controller.processMouseMovedEvent(mouse(20, 20, 0));

        // Assert
        assertThat(pressed).isFalse();
        assertThat(dragged).isFalse();
        assertThat(released).isFalse();
        assertThat(clicked).isFalse();
        assertThat(moved).isFalse();
        assertThat(camera.toString()).isEqualTo(before);
    }

    @Test
    void given_otherCamera_when_set_then_controlsIt()
    {
        // 1. Arrange
        Camera first = new Camera();
        Camera second = new Camera();
        CameraControllerAquynza controller = new CameraControllerAquynza(first);

        // Action
        controller.setCamera(second);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_X));

        // Assert
        assertThat(controller.getCamera()).isSameAs(second);
        assertVector(second.getPosition(), 0.25, -5, 1);
        assertVector(first.getPosition(), 0, -5, 1);
    }
}
