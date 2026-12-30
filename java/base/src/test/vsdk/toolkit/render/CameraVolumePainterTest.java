package vsdk.toolkit.render;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the presentation of the viewing volume of a camera.
*/
class CameraVolumePainterTest
{
    private static final double EPS = 1.0e-9;

    private static Camera createCamera(int projectionMode)
    {
        Camera camera = new Camera();

        camera.setProjectionMode(projectionMode);
        camera.updateViewportResize(400, 200);
        camera.setNearPlaneDistance(1);
        camera.setFarPlaneDistance(10);
        return camera;
    }

    @Test
    void given_perspectiveCamera_when_painted_then_isTheOriginAndTheVolume()
    {
        // 1. Arrange
        Camera camera = createCamera(Camera.PROJECTION_MODE_PERSPECTIVE);
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        CameraVolumePainter.paint(list, camera);

        // Assert
        assertThat(list.getPrimitives()).hasSize(2);
        Gizmo3DDrawList.Primitive origin = list.getPrimitives().get(0);
        Gizmo3DDrawList.Primitive volume = list.getPrimitives().get(1);
        assertThat(origin.getNumberOfVertices()).isEqualTo(3 * 2);
        assertThat(origin.getLineWidth()).isEqualTo(CameraVolumePainter.ORIGIN_LINE_WIDTH);
        assertThat(origin.getColor(0)).isEqualTo(CameraVolumePainter.ORIGIN_COLOR);
        assertThat(origin.getVertex(1).x()).isCloseTo(CameraVolumePainter.ORIGIN_SIZE, offset(EPS));
        // Two planes of 8 segments, and 4 edges
        assertThat(volume.getNumberOfVertices()).isEqualTo((8 + 8 + 4) * 2);
        assertThat(volume.getLineWidth()).isEqualTo(CameraVolumePainter.FRUSTUM_LINE_WIDTH);
        assertThat(volume.getColor(0)).isEqualTo(CameraVolumePainter.FRUSTUM_COLOR);
        // The near frame is as tall as the field of view at the near plane,
        // and as wide as the aspect of the viewport gives
        double yn = 2 * 1 * Math.tan(Math.toRadians(camera.getFov()) / 2);
        Vector3Dd corner = volume.getVertex(0);
        assertThat(corner.x()).isCloseTo(1, offset(EPS));
        assertThat(corner.y()).isCloseTo(-yn, offset(EPS));
        assertThat(corner.z()).isCloseTo(-yn / 2, offset(EPS));
        // The far plane starts after the 8 segments of the near one
        assertThat(volume.getVertex(16).x()).isCloseTo(10, offset(EPS));
        assertThat(volume.getVertex(16).z()).isCloseTo(-yn * 5, offset(EPS));
    }

    @Test
    void given_orthogonalCamera_when_painted_then_bothPlanesHaveTheSameFrame()
    {
        // 1. Arrange
        Camera camera = createCamera(Camera.PROJECTION_MODE_ORTHOGONAL);
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        // Action
        CameraVolumePainter.paint(list, camera);

        // Assert
        Gizmo3DDrawList.Primitive volume = list.getPrimitives().get(1);
        for ( int i = 0; i < 16; i++ ) {
            assertThat(volume.getVertex(16 + i).y())
                .isCloseTo(volume.getVertex(i).y(), offset(EPS));
            assertThat(volume.getVertex(16 + i).z())
                .isCloseTo(volume.getVertex(i).z(), offset(EPS));
        }
        // Wider viewport: the frame is 1 wide and as tall as the aspect gives
        assertThat(volume.getVertex(0).y()).isCloseTo(-0.5, offset(EPS));
        assertThat(volume.getVertex(0).z()).isCloseTo(-0.25, offset(EPS));
    }
}
