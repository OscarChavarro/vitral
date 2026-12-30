package vsdk.toolkit.environment.camera;

import java.util.function.Consumer;
import java.util.stream.Stream;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.MethodSource;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class CameraStateTest
{
    private static final double EPSILON = 1.0e-12;

    /// Every parameter is different from its default value
    private static Camera customCamera()
    {
        final Camera camera = new Camera();

        camera.setName("custom");
        camera.setPosition(new Vector3Dd(1, 2, 3));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(5, -1, 4));
        camera.setFov(35);
        camera.setOrthogonalZoom(3);
        camera.setNearPlaneDistance(0.5);
        camera.setFarPlaneDistance(50);
        camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        camera.updateViewportResize(400, 300);
        return camera;
    }

    private static void expectSameState(Camera actual, Camera expected)
    {
        assertThat(actual.getName()).isEqualTo(expected.getName());
        assertThat(actual.getPosition()).isEqualTo(expected.getPosition());
        assertThat(Vector3Dd.distance(actual.getFocusedPosition(), expected.getFocusedPosition()))
            .isCloseTo(0, within(EPSILON));
        assertThat(Vector3Dd.distance(actual.getUp(), expected.getUp())).isCloseTo(0, within(EPSILON));
        assertThat(Vector3Dd.distance(actual.getLeft(), expected.getLeft())).isCloseTo(0, within(EPSILON));
        assertThat(actual.getFov()).isEqualTo(expected.getFov());
        assertThat(actual.getOrthogonalZoom()).isEqualTo(expected.getOrthogonalZoom());
        assertThat(actual.getNearPlaneDistance()).isEqualTo(expected.getNearPlaneDistance());
        assertThat(actual.getFarPlaneDistance()).isEqualTo(expected.getFarPlaneDistance());
        assertThat(actual.getProjectionMode()).isEqualTo(expected.getProjectionMode());
        assertThat(actual.getViewportXSize()).isEqualTo(expected.getViewportXSize());
        assertThat(actual.getViewportYSize()).isEqualTo(expected.getViewportYSize());
        assertThat(Vector3Dd.distance(actual.getRightWithScale(), expected.getRightWithScale()))
            .isCloseTo(0, within(EPSILON));
        assertThat(Vector3Dd.distance(actual.getUpWithScale(), expected.getUpWithScale()))
            .isCloseTo(0, within(EPSILON));
    }

    @Test
    void given_aCamera_when_copyConstructed_then_allItsStateIsCopied()
    {
        // 1. Arrange
        final Camera camera = customCamera();

        // Action
        final Camera copy = new Camera(camera);

        // Assert
        expectSameState(copy, camera);
    }

    @Test
    void given_aCamera_when_cloningAnother_then_itsStateAndVersionChange()
    {
        // 1. Arrange
        final Camera other = customCamera();
        final Camera camera = new Camera();
        final long version = camera.getModificationVersion();

        // Action
        camera.clone(other);

        // Assert
        expectSameState(camera, other);
        assertThat(camera.getModificationVersion()).isGreaterThan(version);
    }

    static Stream<Consumer<Camera>> changes()
    {
        return Stream.of(
            camera -> camera.setName("other"),
            camera -> camera.setPosition(new Vector3Dd(7, 7, 7)),
            camera -> camera.setFocusedPositionDirect(new Vector3Dd(7, 7, 7)),
            camera -> camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(7, 7, 7)),
            camera -> camera.setUpDirect(new Vector3Dd(0, 1, 1)),
            camera -> camera.setLeftDirect(new Vector3Dd(0, 1, 1)),
            camera -> camera.setUpMaintainingOrthogonality(new Vector3Dd(0, 1, 1)),
            camera -> camera.setFov(10),
            camera -> camera.setNearPlaneDistance(2),
            camera -> camera.setFarPlaneDistance(20),
            camera -> camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE),
            camera -> camera.setOrthogonalZoom(2),
            camera -> camera.setRotation(new Matrix4x4d()),
            camera -> camera.updateViewportResize(10, 10));
    }

    @ParameterizedTest
    @MethodSource("changes")
    void given_aCamera_when_changingAnyParameter_then_itsVersionIncreases(Consumer<Camera> change)
    {
        // 1. Arrange
        final Camera camera = customCamera();
        final long version = camera.getModificationVersion();

        // Action
        change.accept(camera);

        // Assert
        assertThat(camera.getModificationVersion()).isGreaterThan(version);
    }

    @Test
    void given_aFocusedPosition_when_setDirectly_then_onlyTheFrontChanges()
    {
        // 1. Arrange
        final Camera camera = customCamera();
        final Vector3Dd up = camera.getUp();
        final Vector3Dd left = camera.getLeft();

        // Action
        camera.setFocusedPositionDirect(new Vector3Dd(1, 2, -4));

        // Assert
        assertThat(camera.getFront()).isEqualTo(new Vector3Dd(0, 0, -1));
        assertThat(camera.getFocusedPosition()).isEqualTo(new Vector3Dd(1, 2, -4));
        assertThat(camera.getUp()).isEqualTo(up);
        assertThat(camera.getLeft()).isEqualTo(left);
    }

    @Test
    void given_aRotation_when_set_then_itsColumnsAreTheFrame()
    {
        // 1. Arrange
        final Camera camera = new Camera();
        final Matrix4x4d rotation = new Matrix4x4d().eulerAnglesRotation(0.3, -0.5, 0.7);

        // Action
        camera.setRotation(rotation);
        final Matrix4x4d result = camera.getRotation();

        // Assert
        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                assertThat(result.get(i, j)).isCloseTo(rotation.get(i, j), within(EPSILON));
            }
        }
        assertThat(Vector3Dd.distance(camera.getFront(), rotation.multiply(new Vector3Dd(1, 0, 0))))
            .isCloseTo(0, within(EPSILON));
    }

    @Test
    void given_aCamera_when_exportingASnapshot_then_itHasItsState()
    {
        // 1. Arrange
        final Camera camera = customCamera();

        // Action
        final CameraSnapshot snapshot = camera.exportToCameraSnapshot();

        // Assert
        assertThat(snapshot.getEyePosition()).isEqualTo(camera.getPosition());
        assertThat(Vector3Dd.distance(snapshot.getFront(), camera.getFront())).isCloseTo(0, within(EPSILON));
        assertThat(Vector3Dd.distance(snapshot.getLeft(), camera.getLeft())).isCloseTo(0, within(EPSILON));
        assertThat(Vector3Dd.distance(snapshot.getUp(), camera.getUp())).isCloseTo(0, within(EPSILON));
        assertThat(Vector3Dd.distance(snapshot.getDir(), camera.getFront().multiply(0.5)))
            .isCloseTo(0, within(EPSILON));
        assertThat(Vector3Dd.distance(snapshot.getUpWithScale(), camera.getUpWithScale()))
            .isCloseTo(0, within(EPSILON));
        assertThat(Vector3Dd.distance(snapshot.getRightWithScale(), camera.getRightWithScale()))
            .isCloseTo(0, within(EPSILON));
        assertThat(snapshot.getProjectionMode()).isEqualTo(Camera.PROJECTION_MODE_ORTHOGONAL);
        assertThat(snapshot.getOrthogonalZoom()).isEqualTo(3);
        assertThat(snapshot.getViewportXSize()).isEqualTo(400);
        assertThat(snapshot.getViewportYSize()).isEqualTo(300);
        assertThat(snapshot.getNearPlaneDistance()).isEqualTo(0.5);
        assertThat(snapshot.getFarPlaneDistance()).isEqualTo(50);
    }

    @Test
    void given_anotherViewport_when_exportingASnapshot_then_theCameraTakesIt()
    {
        // 1. Arrange
        final Camera camera = customCamera();

        // Action
        final CameraSnapshot snapshot = camera.exportToCameraSnapshot(80, 20);

        // Assert
        assertThat(snapshot.getViewportXSize()).isEqualTo(80);
        assertThat(snapshot.getViewportYSize()).isEqualTo(20);
        assertThat(snapshot.getRightWithScale().length() / snapshot.getUpWithScale().length())
            .isCloseTo(4, within(EPSILON));
        assertThat(camera.getViewportXSize()).isEqualTo(80);
        assertThat(camera.getViewportYSize()).isEqualTo(20);
    }

    @Test
    void given_aSnapshotWithoutClippingPlanes_when_created_then_itHasTheOnesOfANewCamera()
    {
        // 1. Arrange
        final Camera camera = new Camera();
        final Vector3Dd any = new Vector3Dd(1, 0, 0);

        // Action
        final CameraSnapshot snapshot = new CameraSnapshot(any, any, any, any,
            Camera.PROJECTION_MODE_PERSPECTIVE, 1, 10, 10, any, any, any);

        // Assert
        assertThat(snapshot.getNearPlaneDistance()).isEqualTo(camera.getNearPlaneDistance());
        assertThat(snapshot.getFarPlaneDistance()).isEqualTo(camera.getFarPlaneDistance());
    }

    @Test
    void given_cameras_when_convertingToString_then_theirProjectionIsDescribed()
    {
        // 1. Arrange
        final Camera perspective = new Camera();
        final Camera orthogonal = customCamera();
        final Camera unknown = new Camera();
        unknown.setProjectionMode(99);

        // Action
        final String perspectiveText = perspective.toString();
        final String orthogonalText = orthogonal.toString();
        final String unknownText = unknown.toString();

        // Assert
        assertThat(perspectiveText).contains("PERSPECTIVE", "fov = 60", "Projection matrix");
        assertThat(orthogonalText).contains("\"custom\"", "PARALEL", "Orthogonal zoom = 3",
            "Projection matrix");
        assertThat(unknownText).contains("UNKNOWN Camera projection mode!");
    }
}
