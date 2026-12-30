package vsdk.toolkit.environment.camera;

import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class CameraTest
{
    private static final double EPSILON = 1.0e-12;

    /// The frame is orthonormal, and up x front is left
    private static void expectFrame(Camera camera)
    {
        final Vector3Dd up = camera.getUp();
        final Vector3Dd front = camera.getFront();
        final Vector3Dd left = camera.getLeft();

        assertThat(up.length()).isCloseTo(1.0, within(EPSILON));
        assertThat(front.length()).isCloseTo(1.0, within(EPSILON));
        assertThat(up.dotProduct(front)).isCloseTo(0.0, within(EPSILON));
        assertThat(Vector3Dd.distance(up.crossProduct(front), left))
            .isCloseTo(0.0, within(EPSILON));
    }

    private static void expectFinite(Matrix4x4d matrix)
    {
        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                assertThat(matrix.get(i, j)).isFinite();
            }
        }
    }

    @ParameterizedTest
    @CsvSource({"0, 0, 5", "0, 0, -5", "3, 0, 0", "0, -2, 0", "1, 2, 3", "1.0e-9, 0, 4"})
    void given_anyDirection_when_focused_then_frameIsOrthonormal(double x, double y, double z)
    {
        // 1. Arrange
        final Camera camera = new Camera();
        camera.setPosition(new Vector3Dd(0, 0, 0));
        camera.setUpDirect(new Vector3Dd(0, 0, 1));

        // Action
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(x, y, z));

        // Assert
        expectFrame(camera);
        assertThat(Vector3Dd.distance(camera.getFront(), new Vector3Dd(x, y, z).normalized()))
            .isCloseTo(0.0, within(EPSILON));
    }

    /// The new vector is a hint, which is made orthogonal to the front direction
    @ParameterizedTest
    @CsvSource({"0, 0, 1", "1, 1, 1", "0, 5, 0", "0, -5, 0", "-3, 1, 0"})
    void given_upHint_when_setMaintainingOrthogonality_then_frameIsOrthonormal(
        double x, double y, double z)
    {
        // 1. Arrange
        final Camera camera = new Camera();
        camera.setPosition(new Vector3Dd(0, 0, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 2, 0));

        // Action
        camera.setUpMaintainingOrthogonality(new Vector3Dd(x, y, z));

        // Assert
        expectFrame(camera);
        assertThat(camera.getUp().dotProduct(new Vector3Dd(x, y, z)))
            .isGreaterThanOrEqualTo(-EPSILON);
    }

    @ParameterizedTest
    @CsvSource({"0, 0, 1", "0, 0, -3"})
    void given_upParallelToFront_when_updateVectors_then_frameIsRepaired(
        double x, double y, double z)
    {
        // 1. Arrange
        final Camera camera = new Camera();
        camera.setPosition(new Vector3Dd(0, 0, 0));
        camera.setFocusedPositionDirect(new Vector3Dd(0, 0, 1));
        camera.setUpDirect(new Vector3Dd(x, y, z));

        // Action
        camera.updateVectors();

        // Assert
        expectFrame(camera);
        expectFinite(camera.calculateProjectionMatrix());
        expectFinite(camera.getNormalizingTransformation());
    }

    /// As in a window that is minimized
    @ParameterizedTest
    @CsvSource({"0, 0", "0, 100", "100, 0"})
    void given_emptyViewport_when_updateVectors_then_valuesAreFinite(int width, int height)
    {
        // 1. Arrange
        final Camera camera = new Camera();
        camera.updateViewportResize(width, height);

        // Action
        camera.updateVectors();

        // Assert
        expectFinite(camera.getNormalizingTransformation());
        assertThat(camera.getRightWithScale().length()).isPositive().isFinite();
    }
}
