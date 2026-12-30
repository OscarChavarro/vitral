package vsdk.toolkit.gui.camera;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The numeric keypad of the camera controller in the style of Blender. The
default camera is at (0, -5, 1), looks along +y with +z up and -x left.
*/
class CameraControllerBlenderTest
{
    private static final double EPSILON = 1.0e-9;

    private static KeyEvent key(int keycode, int modifierMask)
    {
        KeyEvent event = new KeyEvent();
        event.setKeycode(keycode);
        event.setModifierMask(modifierMask);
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

    private static void assertVector(Vector3Dd actual, double x, double y, double z)
    {
        assertThat(actual.x()).isCloseTo(x, within(EPSILON));
        assertThat(actual.y()).isCloseTo(y, within(EPSILON));
        assertThat(actual.z()).isCloseTo(z, within(EPSILON));
    }

    @Test
    void given_keys4And6_when_pressed_then_turnCameraAndPositionAroundZ()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerBlender controller = new CameraControllerBlender(camera);
        double s = Math.sin(Math.toRadians(5));
        double c = Math.cos(Math.toRadians(5));

        // Action
        boolean turned = controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM4, 0));

        // Assert
        assertThat(turned).isTrue();
        assertVector(camera.getPosition(), -5 * s, -5 * c, 1);
        assertVector(camera.getFront(), s, c, 0);
        assertThat(camera.getOrthogonalZoom()).isCloseTo(1 / Math.sqrt(26), within(EPSILON));

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM6, 0));

        // Assert
        assertVector(camera.getPosition(), 0, -5, 1);
        assertVector(camera.getFront(), 0, 1, 0);
    }

    @Test
    void given_keys8And2_when_pressed_then_turnAroundTheLeftAxis()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerBlender controller = new CameraControllerBlender(camera);
        double s = Math.sin(Math.toRadians(5));
        double c = Math.cos(Math.toRadians(5));

        // Action
        boolean turned = controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM8, 0));

        // Assert
        assertThat(turned).isTrue();
        assertVector(camera.getPosition(), 0, -5 * c + s, 5 * s + c);
        assertVector(camera.getFront(), 0, c, -s);

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM2, 0));

        // Assert
        assertVector(camera.getPosition(), 0, -5, 1);
        assertVector(camera.getFront(), 0, 1, 0);
    }

    @Test
    void given_controlAndArrowKeys_when_pressed_then_moveAlongLeftAndUpAxes()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerBlender controller = new CameraControllerBlender(camera);
        int control = KeyEvent.MASK_CTRL;

        // Action
        boolean moved = controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM4, control));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM8, control));

        // Assert
        assertThat(moved).isTrue();
        assertVector(camera.getPosition(), -100, -5, 101);
        assertVector(camera.getFocusedPosition(), -100, 5, 101);
        assertVector(camera.getFront(), 0, 1, 0);
        assertThat(camera.getOrthogonalZoom())
            .isCloseTo(1 / camera.getPosition().length(), within(EPSILON));

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM6, control));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM2, control));

        // Assert
        assertVector(camera.getPosition(), 0, -5, 1);
        assertVector(camera.getFocusedPosition(), 0, 5, 1);
    }

    @Test
    void given_plusMinusOneAndFive_when_pressed_then_advanceResetAndSwitchProjection()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerBlender controller = new CameraControllerBlender(camera);

        // Action
        boolean advanced = controller.processKeyPressedEvent(key(KeyEvent.KEY_NUMPLUS, 0));

        // Assert
        assertThat(advanced).isTrue();
        assertVector(camera.getPosition(), 0, 95, 1);
        assertVector(camera.getFocusedPosition(), 0, 105, 1);

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUMMINUS, 0));
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM4, 0));
        boolean reset = controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM1, 0));

        // Assert
        assertThat(reset).isTrue();
        assertVector(camera.getFront(), 1, 0, 0);
        assertVector(camera.getLeft(), 0, 1, 0);
        assertVector(camera.getUp(), 0, 0, 1);

        // Action
        boolean switched = controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM5, 0));

        // Assert
        assertThat(switched).isTrue();
        assertThat(camera.getProjectionMode()).isEqualTo(Camera.PROJECTION_MODE_ORTHOGONAL);
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM5, 0));
        assertThat(camera.getProjectionMode()).isEqualTo(Camera.PROJECTION_MODE_PERSPECTIVE);
    }

    @Test
    void given_cameraNearTheOrigin_when_aKeyIsPressed_then_orthogonalZoomIsTen()
    {
        // 1. Arrange
        Camera camera = new Camera();
        camera.setPosition(new Vector3Dd(0, 0, 0.05));
        CameraControllerBlender controller = new CameraControllerBlender(camera);

        // Action
        controller.processKeyPressedEvent(key(KeyEvent.KEY_NUM5, 0));

        // Assert
        assertThat(camera.getOrthogonalZoom()).isCloseTo(10, within(EPSILON));
    }

    @Test
    void given_otherKeysAndMouseEvents_when_processed_then_changeNothing()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerBlender controller = new CameraControllerBlender(camera);
        String before = camera.toString();
        MouseEvent wheel = mouse(0, 0, 0);
        wheel.setClicks(1);

        // Action
        controller.setDeltaMovement(3);
        boolean[] results = {
            controller.processKeyPressedEvent(key(KeyEvent.KEY_X, 0)),
            controller.processKeyPressedEvent(key(KeyEvent.KEY_x, 0)),
            controller.processKeyPressedEvent(key(KeyEvent.KEY_N, 0)),
            controller.processKeyReleasedEvent(key(KeyEvent.KEY_NUM4, 0)),
            controller.processMousePressedEvent(mouse(1, 1, 0)),
            controller.processMouseReleasedEvent(mouse(1, 1, 0)),
            controller.processMouseClickedEvent(mouse(1, 1, 0)),
            controller.processMouseMovedEvent(mouse(2, 2, 0)),
            controller.processMouseDraggedEvent(mouse(3, 3, MouseEvent.BUTTON1_DOWN_MASK)),
            controller.processMouseWheelEvent(wheel)};

        // Assert
        for ( int i = 0; i < results.length; i++ ) {
            assertThat(results[i]).isFalse();
        }
        assertThat(camera.toString()).isEqualTo(before);
        assertThat(controller.getCamera()).isSameAs(camera);

        // Action
        Camera other = new Camera();
        controller.setCamera(other);

        // Assert
        assertThat(controller.getCamera()).isSameAs(other);
    }
}
