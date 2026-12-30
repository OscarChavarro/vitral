package vsdk.toolkit.gui.gizmo;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the state of an `InfinitePlaneGizmo` and the frame that represents
its plane, which covers an eighth of the area seen by the camera.
*/
class InfinitePlaneGizmoTest
{
    private static final double EPS = 1.0e-9;

    /// Camera at (0, -5, 0) looking along +Y, that sees a square of 8 x 8
    private static void prepareOrthogonalCamera(Camera camera)
    {
        camera.updateViewportResize(400, 400);
        camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        camera.setOrthogonalZoom(0.25);
        camera.setPosition(new Vector3Dd(0, -5, 0));
        camera.updateVectors();
    }

    /**
    Checks that the frame of the gizmo is a square of the given side, centered
    at the point and contained in the plane.
    */
    private static void expectSquareFrame(InfinitePlaneGizmo gizmo, Camera camera, double side)
    {
        Vector3Dd[] corners = gizmo.buildFrameCorners(camera);
        Vector3Dd center = new Vector3Dd(0, 0, 0);

        for ( int i = 0; i < 4; i++ ) {
            Vector3Dd edge = corners[(i + 1) % 4].subtract(corners[i]);
            Vector3Dd nextEdge = corners[(i + 2) % 4].subtract(corners[(i + 1) % 4]);

            center = center.add(corners[i].multiply(0.25));
            assertThat(edge.length()).isCloseTo(side, offset(1.0e-6));
            assertThat(edge.dotProduct(nextEdge)).isCloseTo(0.0, offset(1.0e-6));
            assertThat(corners[i].subtract(gizmo.getPoint()).dotProduct(gizmo.getNormal())).isCloseTo(0.0, offset(1.0e-6));
        }
        assertThat(center.distance(gizmo.getPoint())).isCloseTo(0.0, offset(1.0e-6));
    }

    @Test
    void given_aNewGizmo_when_reading_then_isTheVisibleGroundPlane()
    {
        // Action
        InfinitePlaneGizmo gizmo = new InfinitePlaneGizmo();

        // Assert
        assertThat(gizmo.isVisible()).isTrue();
        assertThat(gizmo.getPoint().length()).isCloseTo(0.0, offset(EPS));
        assertThat(gizmo.getNormal().distance(new Vector3Dd(0, 0, 1))).isCloseTo(0.0, offset(EPS));
        assertThat(gizmo.getPlane().getNormal().normalized().distance(new Vector3Dd(0, 0, 1))).isCloseTo(0.0, offset(EPS));
        assertThat(gizmo.getFrameColor().distance(InfinitePlaneGizmo.DEFAULT_FRAME_COLOR)).isCloseTo(0.0, offset(EPS));
        assertThat(gizmo.getDisableAfterElapsedSeconds()).isCloseTo(2.0, offset(EPS));
        assertThat(gizmo.acquireSnapshot()).isNull();
    }

    @Test
    void given_aPlane_when_set_then_isAppliedWhenTheSnapshotIsAcquired()
    {
        // 1. Arrange
        InfinitePlaneGizmo gizmo = new InfinitePlaneGizmo();

        gizmo.setVisible(false);

        // Action
        gizmo.setPlane(new Vector3Dd(1, 2, 3), new Vector3Dd(0, 4, 0));
        Vector3Dd pointBefore = gizmo.getPoint();
        InfinitePlaneGizmo.PlaneSnapshot snapshot = gizmo.acquireSnapshot();
        boolean acquired = snapshot != null;

        // Assert
        assertThat(gizmo.isVisible()).isTrue();
        assertThat(pointBefore.length()).isCloseTo(0.0, offset(EPS));
        assertThat(acquired).isTrue();
        assertThat(gizmo.getPoint().distance(new Vector3Dd(1, 2, 3))).isCloseTo(0.0, offset(EPS));
        assertThat(gizmo.getNormal().distance(new Vector3Dd(0, 1, 0))).isCloseTo(0.0, offset(EPS));
        // The point is in the plane, and the origin is not
        assertThat(gizmo.getPlane().doContainmentTest(new Vector3Dd(7, 2, 8), EPS)).isEqualTo(0);
        assertThat(gizmo.getPlane().doContainmentTest(new Vector3Dd(0, 0, 0), EPS)).isNotEqualTo(0);
        assertThat(gizmo.acquireSnapshot()).isNull();
    }

    @Test
    void given_aZeroNormal_when_set_then_isIgnored()
    {
        // 1. Arrange
        InfinitePlaneGizmo gizmo = new InfinitePlaneGizmo();
        InfinitePlane plane = new InfinitePlane(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, 0));

        // Action
        gizmo.setPlane(new Vector3Dd(1, 2, 3), new Vector3Dd(0, 0, 0));
        gizmo.setPlane(plane, new Vector3Dd(1, 2, 3), new Vector3Dd(0, 0, 0));

        // Assert
        assertThat(gizmo.acquireSnapshot()).isNull();
    }

    @Test
    void given_aZeroNormal_when_creatingASnapshot_then_isRejected()
    {
        // 1. Arrange
        InfinitePlane plane = new InfinitePlane(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, 0));
        Vector3Dd zero = new Vector3Dd(0, 0, 0);

        // Action / Assert
        assertThatThrownBy(() -> new InfinitePlaneGizmo.PlaneSnapshot(plane, zero, zero))
            .isInstanceOf(IllegalArgumentException.class);
    }

    @Test
    void given_recentData_when_updated_then_theGizmoIsStillVisible()
    {
        // 1. Arrange
        InfinitePlaneGizmo gizmo = new InfinitePlaneGizmo();

        gizmo.setDisableAfterElapsedSeconds(3600.0);
        gizmo.setPlane(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0));

        // Action
        gizmo.update();

        // Assert
        assertThat(gizmo.isVisible()).isTrue();
        assertThat(gizmo.getDisableAfterElapsedSeconds()).isCloseTo(3600.0, offset(0.0));
        assertThat(gizmo.getPreviousDataTime()).isEqualTo(gizmo.getLastDataTime());
    }

    @Test
    void given_anOrthogonalCamera_when_buildingTheFrame_then_itsAreaGrowsWithTheTilt()
    {
        // 1. Arrange
        Camera camera = new Camera();
        InfinitePlaneGizmo gizmo = new InfinitePlaneGizmo();

        prepareOrthogonalCamera(camera);

        // Action / Assert
        // Facing the camera: an eighth of 8 x 8
        gizmo.setPlane(new Vector3Dd(1, 0, 2), new Vector3Dd(0, -1, 0));
        gizmo.acquireSnapshot();
        expectSquareFrame(gizmo, camera, Math.sqrt(8.0));
        // At 60 degrees, the double
        gizmo.setPlane(new Vector3Dd(1, 0, 2), new Vector3Dd(Math.sin(Math.PI / 3), -Math.cos(Math.PI / 3), 0));
        gizmo.acquireSnapshot();
        expectSquareFrame(gizmo, camera, 4.0);
        // Edge on, limited to ten times the area
        gizmo.setPlane(new Vector3Dd(1, 0, 2), new Vector3Dd(0, 0, 1));
        gizmo.acquireSnapshot();
        expectSquareFrame(gizmo, camera, Math.sqrt(80.0));
    }

    @Test
    void given_aPerspectiveCamera_when_buildingTheFrame_then_itFollowsTheDepth()
    {
        // 1. Arrange
        Camera camera = new Camera();
        InfinitePlaneGizmo gizmo = new InfinitePlaneGizmo();

        camera.updateViewportResize(400, 400);
        camera.setPosition(new Vector3Dd(0, -5, 0));
        camera.setFov(90.0);

        // Action
        gizmo.setPlane(new Vector3Dd(0, 0, 0), new Vector3Dd(0, -1, 0));
        gizmo.acquireSnapshot();

        // Assert
        // (at a distance of 5 a field of view of 90 degrees sees 10 x 10)
        expectSquareFrame(gizmo, camera, 10.0 * Math.sqrt(0.125));
    }

    @Test
    void given_noCamera_when_buildingTheFrame_then_thereIsNone()
    {
        // 1. Arrange
        InfinitePlaneGizmo gizmo = new InfinitePlaneGizmo();

        // Action
        boolean built = gizmo.buildFrameCorners(null) != null;

        // Assert
        assertThat(built).isFalse();
    }

    @Test
    void given_aFrameColor_when_set_then_isKept()
    {
        // 1. Arrange
        InfinitePlaneGizmo gizmo = new InfinitePlaneGizmo();

        // Action
        gizmo.setFrameColor(new ColorRgb(0.25, 0.5, 0.75));

        // Assert
        assertThat(gizmo.getFrameColor().distance(new ColorRgb(0.25, 0.5, 0.75))).isCloseTo(0.0, offset(EPS));
    }
}
