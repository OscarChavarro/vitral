package vsdk.toolkit.gui.camera;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The keys, the drags and the wheel of the camera controller that orbits the
camera around a point of interest. The default camera is at (0, -5, 1),
looks along +y with +z up, and the point of interest is the origin; the
arrow tests move it to (0, -5, 0), where it looks at the point (opposite
arrows undo each other only for a camera that looks at the point).
*/
class CameraControllerOrbiterTest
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

    @Test
    void given_leftAndRightArrows_when_pressed_then_orbitAroundUpLookingAtThePoint()
    {
        // 1. Arrange
        Camera camera = new Camera();
        camera.setPosition(new Vector3Dd(0, -5, 0));
        CameraControllerOrbiter controller = new CameraControllerOrbiter(camera);
        double s = Math.sin(Math.toRadians(5));
        double c = Math.cos(Math.toRadians(5));

        // Action
        boolean left = controller.processKeyPressedEvent(key(KeyEvent.KEY_LEFT));

        // Assert
        assertThat(left).isTrue();
        assertVector(camera.getPosition(), 5 * s, -5 * c, 0);
        assertVector(camera.getFocusedPosition(), 0, 0, 0);

        // Action
        boolean right = controller.processKeyPressedEvent(key(KeyEvent.KEY_RIGHT));

        // Assert
        assertThat(right).isTrue();
        assertVector(camera.getPosition(), 0, -5, 0);
        assertVector(controller.getPointOfInterest(), 0, 0, 0);
    }

    @Test
    void given_upAndDownArrows_when_pressed_then_orbitAroundLeftAxis()
    {
        // 1. Arrange
        Camera camera = new Camera();
        camera.setPosition(new Vector3Dd(0, -5, 0));
        CameraControllerOrbiter controller = new CameraControllerOrbiter(camera);
        double s = Math.sin(Math.toRadians(5));
        double c = Math.cos(Math.toRadians(5));

        // Action
        boolean up = controller.processKeyPressedEvent(key(KeyEvent.KEY_UP));

        // Assert
        assertThat(up).isTrue();
        assertVector(camera.getPosition(), 0, -5 * c, -5 * s);
        assertVector(camera.getFocusedPosition(), 0, 0, 0);

        // Action
        boolean down = controller.processKeyPressedEvent(key(KeyEvent.KEY_DOWN));

        // Assert
        assertThat(down).isTrue();
        assertVector(camera.getPosition(), 0, -5, 0);
    }

    @Test
    void given_cameraAtThePointOfInterest_when_orbiting_then_reportsNoChange()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerOrbiter controller = new CameraControllerOrbiter(camera);
        controller.setPointOfInterest(camera.getPosition());
        controller.processMousePressedEvent(mouse(10, 10, 0));

        // Action
        boolean byKey = controller.processKeyPressedEvent(key(KeyEvent.KEY_LEFT));
        boolean drag = controller.processMouseDraggedEvent(
            mouse(15, 10, MouseEvent.BUTTON1_DOWN_MASK));

        // Assert
        assertThat(byKey).isFalse();
        assertThat(drag).isFalse();
        assertVector(camera.getPosition(), 0, -5, 1);
        assertVector(camera.getFront(), 0, 1, 0);
    }

    @Test
    void given_leftButtonDrag_when_dragging_then_orbitsAgainstTheHorizontalChange()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerOrbiter controller = new CameraControllerOrbiter(camera);
        controller.processMousePressedEvent(mouse(10, 10, 0));

        // Action
        boolean orbited = controller.processMouseDraggedEvent(
            mouse(15, 10, MouseEvent.BUTTON1_DOWN_MASK));

        // Assert
        assertThat(orbited).isTrue();
        assertVector(camera.getPosition(), -5 * Math.sin(0.05), -5 * Math.cos(0.05), 1);
        assertVector(camera.getFocusedPosition(), 0, 0, 0);
    }

    @Test
    void given_translationKeys_when_pressed_then_movePointOfInterestToTheFocus()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerOrbiter controller = new CameraControllerOrbiter(camera);
        controller.setDeltaMovement(2);

        // Action
        boolean moved = controller.processKeyPressedEvent(key(KeyEvent.KEY_x));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_Y));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_Z));

        // Assert
        assertThat(moved).isTrue();
        assertThat(controller.getDeltaMovement()).isEqualTo(2);
        assertVector(camera.getPosition(), -2, -3, 3);
        assertVector(controller.getPointOfInterest(), -2, 7, 3);

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_X));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_y));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_z));

        // Assert
        assertVector(camera.getPosition(), 0, -5, 1);
        assertVector(controller.getPointOfInterest(), 0, 5, 1);
    }

    @Test
    void given_pointsOfInterest_when_setAndRead_then_areCopiesAndNullIsTheOrigin()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerOrbiter controller = new CameraControllerOrbiter(camera);

        // Action
        controller.setPointOfInterest(new Vector3Dd(1, 2, 3));
        Vector3Dd point = controller.getPointOfInterest();
        controller.setPointOfInterest(null);

        // Assert
        assertVector(point, 1, 2, 3);
        assertVector(controller.getPointOfInterest(), 0, 0, 0);
    }

    @Test
    void given_rollViewVolumeAndOtherKeys_when_pressed_then_keepThePointOfInterest()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerOrbiter controller = new CameraControllerOrbiter(camera);

        // Action / Assert
        assertThat(controller.processKeyPressedEvent(key(KeyEvent.KEY_S))).isTrue();
        assertVector(camera.getFront(), 0, 1, 0);
        assertThat(camera.getUp().z()).isCloseTo(Math.cos(Math.toRadians(5)), within(EPSILON));
        assertThat(controller.processKeyPressedEvent(key(KeyEvent.KEY_s))).isTrue();
        assertVector(camera.getUp(), 0, 0, 1);

        assertThat(controller.processKeyPressedEvent(key(KeyEvent.KEY_p))).isTrue();
        assertThat(controller.processKeyPressedEvent(key(KeyEvent.KEY_a))).isTrue();
        assertThat(camera.getOrthogonalZoom()).isCloseTo(2, within(EPSILON));
        assertThat(controller.processKeyPressedEvent(key(KeyEvent.KEY_N))).isTrue();
        assertThat(camera.getNearPlaneDistance()).isCloseTo(0.06, within(EPSILON));

        assertThat(controller.processKeyPressedEvent(key(KeyEvent.KEY_i))).isFalse();
        assertThat(controller.processKeyPressedEvent(key(KeyEvent.KEY_F1))).isFalse();
        assertThat(controller.processKeyReleasedEvent(key(KeyEvent.KEY_x))).isFalse();
        assertVector(camera.getPosition(), 0, -5, 1);
        assertVector(controller.getPointOfInterest(), 0, 0, 0);
    }

    @Test
    void given_wheelClicks_when_rolled_then_widenOrNarrowFovAndZoom()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerOrbiter controller = new CameraControllerOrbiter(camera);

        // Action / Assert
        assertThat(controller.processMouseWheelEvent(wheel(1))).isTrue();
        assertThat(camera.getFov()).isCloseTo(65, within(EPSILON));
        assertThat(controller.processMouseWheelEvent(wheel(0))).isFalse();
        camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        controller.processMouseWheelEvent(wheel(-2));
        assertThat(camera.getOrthogonalZoom()).isCloseTo(4, within(EPSILON));
    }

    @Test
    void given_middleAndRightButtonDrags_when_dragging_then_onlyMovingMovesThePoint()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerOrbiter controller = new CameraControllerOrbiter(camera);
        controller.processMousePressedEvent(mouse(10, 10, 0));

        // Action
        boolean moved = controller.processMouseDraggedEvent(
            mouse(14, 13, MouseEvent.BUTTON2_DOWN_MASK));

        // Assert
        assertThat(moved).isTrue();
        assertVector(camera.getPosition(), 0.2, -5, 0.85);
        assertVector(controller.getPointOfInterest(), 0.2, 5, 0.85);

        // Action
        boolean advanced = controller.processMouseDraggedEvent(
            mouse(14, 14, MouseEvent.BUTTON3_DOWN_MASK));
        boolean withoutButton = controller.processMouseDraggedEvent(mouse(20, 20, 0));

        // Assert
        assertThat(advanced).isTrue();
        assertThat(withoutButton).isFalse();
        assertVector(camera.getPosition(), 0.2, -5.05, 0.85);
        assertVector(controller.getPointOfInterest(), 0.2, 5, 0.85);
    }

    @Test
    void given_otherMouseEventsAndCamera_when_processed_then_changeNothingAndSwitchCamera()
    {
        // 1. Arrange
        Camera first = new Camera();
        Camera second = new Camera();
        CameraControllerOrbiter controller = new CameraControllerOrbiter(first);

        // Action
        boolean pressed = controller.processMousePressedEvent(mouse(1, 1, 0));
        boolean released = controller.processMouseReleasedEvent(mouse(1, 1, 0));
        boolean clicked = controller.processMouseClickedEvent(mouse(1, 1, 0));
        boolean moved = controller.processMouseMovedEvent(mouse(2, 2, 0));
        controller.setCamera(second);

        // Assert
        assertThat(pressed).isFalse();
        assertThat(released).isFalse();
        assertThat(clicked).isFalse();
        assertThat(moved).isFalse();
        assertThat(controller.getCamera()).isSameAs(second);
    }
}
