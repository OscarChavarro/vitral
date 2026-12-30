package vsdk.toolkit.gui.camera;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Drags and keys of the Orbiter and Aquynza camera controllers that build on
the state left by a previous event: the pressed position, the original
rotation and the point of interest.
*/
class CameraControllerInteractionTest
{
    private static final double EPSILON = 1.0e-12;

    @Test
    void given_orbiterSecondaryDrag_when_rotating_then_cameraKeepsOriginalBasisAndAppliesSingleDelta()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerOrbiter controller = new CameraControllerOrbiter(camera);
        Matrix4x4d originalRotation = camera.getRotation();
        Vector3Dd frontAxis = extractColumn(originalRotation, 0);
        Matrix4x4d expectedRotation = new Matrix4x4d()
            .axisRotation(0.05, frontAxis.x(), frontAxis.y(), frontAxis.z())
            .multiply(originalRotation);

        // Action
        controller.processMousePressedEvent(mouseEvent(10, 10, 0));
        boolean updated = controller.processMouseDraggedEvent(
            mouseEvent(15, 10, MouseEvent.BUTTON3_DOWN_MASK));

        // Assert
        assertThat(updated).isTrue();
        assertMatrixEquals(camera.getRotation(), expectedRotation);
    }

    @Test
    void given_aquynzaPrimaryDrag_when_rotating_then_cameraAppliesBothDragDeltasOverOriginalRotation()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerAquynza controller = new CameraControllerAquynza(camera);
        Matrix4x4d originalRotation = camera.getRotation();
        Vector3Dd leftAxis = extractColumn(originalRotation, 1);
        Vector3Dd upAxis = extractColumn(originalRotation, 2);
        Matrix4x4d expectedRotation = new Matrix4x4d()
            .axisRotation(-0.05, upAxis.x(), upAxis.y(), upAxis.z())
            .multiply(
                new Matrix4x4d()
                    .axisRotation(0.03, leftAxis.x(), leftAxis.y(), leftAxis.z())
                    .multiply(originalRotation));

        // Action
        controller.processMousePressedEvent(mouseEvent(10, 10, 0));
        boolean updated = controller.processMouseDraggedEvent(
            mouseEvent(15, 13, MouseEvent.BUTTON1_DOWN_MASK));

        // Assert
        assertThat(updated).isTrue();
        assertMatrixEquals(camera.getRotation(), expectedRotation);
    }

    @Test
    void given_aquynzaSecondaryAdvanceAfterPress_when_dragging_then_verticalDeltaUsesPressedYCoordinate()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerAquynza controller = new CameraControllerAquynza(camera);
        Vector3Dd originalPosition = camera.getPosition();
        Vector3Dd frontAxis = extractColumn(camera.getRotation(), 0);
        Vector3Dd expectedPosition = originalPosition.subtract(
            frontAxis.multiply(0.05));

        // Action
        controller.processMousePressedEvent(mouseEvent(0, 100, 0));
        boolean updated = controller.processMouseDraggedEvent(
            mouseEvent(0, 101, MouseEvent.BUTTON3_DOWN_MASK));

        // Assert
        assertThat(updated).isTrue();
        assertVectorEquals(camera.getPosition(), expectedPosition);
    }

    @Test
    void given_orbiterTranslation_when_orbitingAfterwards_then_usesTranslatedFocusAsPointOfInterest()
    {
        // 1. Arrange
        Camera camera = new Camera();
        CameraControllerOrbiter controller = new CameraControllerOrbiter(camera);
        controller.setPointOfInterest(new Vector3Dd(0, 0, 0));

        // Action
        boolean translated = controller.processKeyPressedEvent(keyEvent(KeyEvent.KEY_X));
        Vector3Dd translatedFocus = camera.getFocusedPosition();
        boolean orbited = controller.processKeyPressedEvent(keyEvent(KeyEvent.KEY_LEFT));

        // Assert
        assertThat(translated).isTrue();
        assertThat(orbited).isTrue();
        assertVectorEquals(controller.getPointOfInterest(), translatedFocus);
        assertVectorEquals(camera.getFocusedPosition(), translatedFocus);
    }

    private static MouseEvent mouseEvent(int x, int y, int modifiers)
    {
        MouseEvent event = new MouseEvent();
        event.setX(x);
        event.setY(y);
        event.setModifiers(modifiers);
        return event;
    }

    private static KeyEvent keyEvent(int keyCode)
    {
        KeyEvent event = new KeyEvent();
        event.setKeycode(keyCode);
        return event;
    }

    private static Vector3Dd extractColumn(Matrix4x4d matrix, int column)
    {
        return new Vector3Dd(matrix.get(0, column), matrix.get(1, column),
            matrix.get(2, column));
    }

    private static void assertMatrixEquals(Matrix4x4d actual, Matrix4x4d expected)
    {
        for ( int row = 0; row < 3; row++ ) {
            for ( int column = 0; column < 3; column++ ) {
                assertThat(actual.get(row, column))
                    .isCloseTo(expected.get(row, column), within(EPSILON));
            }
        }
    }

    private static void assertVectorEquals(Vector3Dd actual, Vector3Dd expected)
    {
        assertThat(actual.x()).isCloseTo(expected.x(), within(EPSILON));
        assertThat(actual.y()).isCloseTo(expected.y(), within(EPSILON));
        assertThat(actual.z()).isCloseTo(expected.z(), within(EPSILON));
    }
}
