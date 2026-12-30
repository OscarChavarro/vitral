package vsdk.toolkit.gui.viewer.doom;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
The plan view of boxes in a view of 400 x 200 pixels.
*/
class DoomViewerPlanViewTest
{
    private static final double EPS = 1.0e-6;

    private static Camera camera()
    {
        Camera camera = new Camera();
        camera.updateViewportResize(400, 200);
        return camera;
    }

    @Test
    void given_box_when_framed_then_orthogonalAndLookingDownWithTheNorthUp()
    {
        // Arrange
        Camera camera = camera();

        // Action
        DoomViewerPlanView.frame(camera, new Vector3Dd(-100, -50, -8), new Vector3Dd(300, 150, 72));

        // Assert
        assertThat(camera.getProjectionMode()).isEqualTo(Camera.PROJECTION_MODE_ORTHOGONAL);
        assertThat(camera.getPosition().x()).isCloseTo(100.0, offset(EPS));
        assertThat(camera.getPosition().y()).isCloseTo(50.0, offset(EPS));
        assertThat(camera.getFront().z()).isCloseTo(-1.0, offset(EPS));
        assertThat(camera.getUp().y()).isCloseTo(1.0, offset(EPS));
        assertThat(camera.getLeft().x()).isCloseTo(-1.0, offset(EPS));
    }

    @Test
    void given_wideBox_when_framed_then_itsWidthFillsTheView()
    {
        // Arrange
        Camera camera = camera();

        // Action
        DoomViewerPlanView.frame(camera, new Vector3Dd(0, 0, 0), new Vector3Dd(1000, 100, 0));

        // Assert: the right side, at 90% of the half of the view
        camera.updateVectors();
        assertThat(camera.projectPoint(new Vector3Dd(1000, 50, 0)).x()).isCloseTo(380.0, offset(EPS));
    }

    @Test
    void given_highBox_when_framed_then_itsHeightFillsTheView()
    {
        // Arrange
        Camera camera = camera();

        // Action
        DoomViewerPlanView.frame(camera, new Vector3Dd(0, 0, 0), new Vector3Dd(100, 1000, 0));

        // Assert
        camera.updateVectors();
        assertThat(camera.projectPoint(new Vector3Dd(50, 1000, 0)).y()).isCloseTo(10.0, offset(EPS));
    }
}
