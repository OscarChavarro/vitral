package vsdk.toolkit.gui.camera;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The camera controller that flies over the ground plane z = 0. The camera
of most tests is at (0, 0, 1000) and looks along +y with +z up.
*/
class CameraControllerGoogleEarthTest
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

    private static Camera cameraAt(double height)
    {
        Camera camera = new Camera();
        camera.setPosition(new Vector3Dd(0, 0, height));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 10, height));
        return camera;
    }

    private static void assertVector(Vector3Dd actual, double x, double y, double z)
    {
        assertThat(actual.x()).isCloseTo(x, within(EPSILON));
        assertThat(actual.y()).isCloseTo(y, within(EPSILON));
        assertThat(actual.z()).isCloseTo(z, within(EPSILON));
    }

    @Test
    void given_wheelClicks_when_rolled_then_lowerOrRaiseByAHeightStepAndFitPlanes()
    {
        // 1. Arrange
        Camera camera = cameraAt(1000);
        CameraControllerGoogleEarth controller = new CameraControllerGoogleEarth(camera);

        // Action
        boolean lowered = controller.processMouseWheelEvent(wheel(-1));

        // Assert
        assertThat(lowered).isTrue();
        assertThat(controller.getJumpStep()).isCloseTo(100, within(EPSILON));
        assertVector(camera.getPosition(), 0, 0, 900);
        assertVector(camera.getFocusedPosition(), 0, 10, 900);
        assertThat(camera.getNearPlaneDistance()).isCloseTo(100, within(EPSILON));
        assertThat(camera.getFarPlaneDistance()).isCloseTo(110000, within(EPSILON));

        // Action
        boolean raised = controller.processMouseWheelEvent(wheel(3));
        boolean still = controller.processMouseWheelEvent(wheel(0));

        // Assert
        assertThat(raised).isTrue();
        assertThat(still).isFalse();
        assertVector(camera.getPosition(), 0, 0, 1000);
        assertThat(camera.getNearPlaneDistance()).isCloseTo(90, within(EPSILON));
        assertThat(camera.getFarPlaneDistance()).isCloseTo(99000, within(EPSILON));
    }

    @Test
    void given_heightsAtTheLimitsOrUnderground_when_stepping_then_cameraStays()
    {
        // 1. Arrange
        double[] heights = {12.5, 9.5e23, 0, -5};
        int[] clicks = {-1, 1, -1, 1};

        for ( int i = 0; i < heights.length; i++ ) {
            Camera camera = cameraAt(heights[i]);
            CameraControllerGoogleEarth controller = new CameraControllerGoogleEarth(camera);

            // Action
            boolean moved = controller.processMouseWheelEvent(wheel(clicks[i]));

            // Assert
            assertThat(moved).isFalse();
            assertThat(camera.getPosition().z()).isEqualTo(heights[i]);
            assertThat(camera.getNearPlaneDistance()).isEqualTo(0.05);
        }

        // Action
        Camera camera = cameraAt(13);
        boolean lowered = new CameraControllerGoogleEarth(camera)
            .processKeyPressedEvent(key(KeyEvent.KEY_z));

        // Assert
        assertThat(lowered).isTrue();
        assertThat(camera.getPosition().z())
            .isCloseTo(CameraControllerGoogleEarth.MINIMUM_HEIGHT, within(EPSILON));
    }

    @Test
    void given_heightAndAxisKeys_when_pressed_then_moveByTheLastHeightStep()
    {
        // 1. Arrange
        Camera camera = cameraAt(1000);
        CameraControllerGoogleEarth controller = new CameraControllerGoogleEarth(camera);

        // Action
        double initialStep = controller.getJumpStep();
        boolean lowered = controller.processKeyPressedEvent(key(KeyEvent.KEY_z));
        boolean movedX = controller.processKeyPressedEvent(key(KeyEvent.KEY_x));
        boolean movedY = controller.processKeyPressedEvent(key(KeyEvent.KEY_Y));

        // Assert
        assertThat(initialStep).isEqualTo(1.0e-17);
        assertThat(lowered).isTrue();
        assertThat(movedX).isTrue();
        assertThat(movedY).isTrue();
        assertVector(camera.getPosition(), -100, 100, 900);
        assertVector(camera.getFocusedPosition(), -100, 110, 900);

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_X));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_y));
        boolean raised = controller.processKeyPressedEvent(key(KeyEvent.KEY_Z));

        // Assert
        assertThat(raised).isTrue();
        assertVector(camera.getPosition(), 0, 0, 1000);
        assertVector(camera.getFocusedPosition(), 0, 10, 1000);
    }

    @Test
    void given_planeViewVolumeAndTurnKeys_when_pressed_then_changeTheCamera()
    {
        // 1. Arrange
        Camera camera = cameraAt(1000);
        CameraControllerGoogleEarth controller = new CameraControllerGoogleEarth(camera);
        double s = Math.sin(Math.toRadians(5));
        double c = Math.cos(Math.toRadians(5));

        // Action / Assert
        assertThat(controller.processKeyPressedEvent(key(KeyEvent.KEY_N))).isTrue();
        assertThat(camera.getNearPlaneDistance()).isCloseTo(0.55, within(EPSILON));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_n));
        assertThat(camera.getNearPlaneDistance()).isCloseTo(0.05, within(EPSILON));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_F));
        assertThat(camera.getFarPlaneDistance()).isCloseTo(100.5, within(EPSILON));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_f));
        assertThat(camera.getFarPlaneDistance()).isCloseTo(100, within(EPSILON));
        assertThat(controller.processKeyPressedEvent(key(KeyEvent.KEY_A))).isTrue();
        assertThat(camera.getFov()).isCloseTo(65, within(EPSILON));
        assertThat(controller.processKeyPressedEvent(key(KeyEvent.KEY_p))).isTrue();
        assertThat(camera.getProjectionMode()).isEqualTo(Camera.PROJECTION_MODE_ORTHOGONAL);

        assertThat(controller.processKeyPressedEvent(key(KeyEvent.KEY_RIGHT))).isTrue();
        assertVector(camera.getFront(), s, c, 0);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_LEFT));
        assertThat(controller.processKeyPressedEvent(key(KeyEvent.KEY_DOWN))).isTrue();
        assertVector(camera.getFront(), 0, c, s);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_UP));
        assertThat(controller.processKeyPressedEvent(key(KeyEvent.KEY_s))).isTrue();
        assertVector(camera.getFront(), 0, 1, 0);
        assertThat(camera.getUp().z()).isCloseTo(c, within(EPSILON));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_S));
        assertVector(camera.getUp(), 0, 0, 1);
        assertVector(camera.getPosition(), 0, 0, 1000);

        assertThat(controller.processKeyPressedEvent(key(KeyEvent.KEY_i))).isFalse();
        assertThat(controller.processKeyPressedEvent(key(KeyEvent.KEY_F1))).isFalse();
        assertThat(controller.processKeyReleasedEvent(key(KeyEvent.KEY_z))).isFalse();
    }

    @Test
    void given_cameraLookingDown_when_dragging_then_groundFollowsTheMouseAndDragBackReturns()
    {
        // 1. Arrange
        Camera camera = new Camera();
        camera.setPosition(new Vector3Dd(0, 0, 100));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
        CameraControllerGoogleEarth controller = new CameraControllerGoogleEarth(camera);
        controller.processMousePressedEvent(mouse(160, 160, MouseEvent.BUTTON1_DOWN_MASK));

        // Action
        boolean dragged = controller.processMouseDraggedEvent(
            mouse(170, 165, MouseEvent.BUTTON1_DOWN_MASK));
        Vector3Dd moved = camera.getPosition();

        // Assert
        assertThat(dragged).isTrue();
        assertThat(moved.z()).isEqualTo(100);
        assertThat(Math.hypot(moved.x(), moved.y())).isGreaterThan(1);

        // Action
        controller.processMouseDraggedEvent(mouse(160, 160, MouseEvent.BUTTON1_DOWN_MASK));

        // Assert
        assertVector(camera.getPosition(), 0, 0, 100);
    }

    @Test
    void given_pixelAboveTheHorizon_when_dragging_then_cameraStays()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerGoogleEarth controller = new CameraControllerGoogleEarth(camera);

        // Action
        boolean pressed = controller.processMousePressedEvent(mouse(160, 0, 0));
        boolean dragged = controller.processMouseDraggedEvent(mouse(160, 10, 0));
        boolean released = controller.processMouseReleasedEvent(mouse(160, 10, 0));
        boolean clicked = controller.processMouseClickedEvent(mouse(160, 10, 0));
        boolean moved = controller.processMouseMovedEvent(mouse(160, 20, 0));

        // Assert
        assertThat(pressed).isFalse();
        assertThat(dragged).isFalse();
        assertThat(released).isFalse();
        assertThat(clicked).isFalse();
        assertThat(moved).isFalse();
        assertVector(camera.getPosition(), 0, -5, 1);
    }

    @Test
    void given_zoomInAndOut_when_called_then_moveWithinTheLimitsAndFitPlanes()
    {
        // 1. Arrange
        Camera camera = cameraAt(1000);
        CameraControllerGoogleEarth controller = new CameraControllerGoogleEarth(camera);

        // Action
        controller.zoomIn(500);
        controller.zoomIn(490);

        // Assert
        assertVector(camera.getPosition(), 0, 0, 500);
        assertThat(camera.getNearPlaneDistance()).isCloseTo(100, within(EPSILON));

        // Action
        controller.zoomOut(1.0e24);
        controller.zoomOut(500);

        // Assert
        assertVector(camera.getPosition(), 0, 0, 1000);
        assertVector(camera.getFocusedPosition(), 0, 10, 1000);
        assertThat(camera.getFarPlaneDistance()).isCloseTo(55000, within(EPSILON));

        // Action
        Camera other = new Camera();
        controller.setDeltaMovement(5);
        controller.setCamera(other);

        // Assert
        assertThat(controller.getCamera()).isSameAs(other);
        assertThat(controller.getJumpStep()).isEqualTo(1.0e-17);
    }
}
