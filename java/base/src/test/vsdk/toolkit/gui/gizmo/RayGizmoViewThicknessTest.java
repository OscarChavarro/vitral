package vsdk.toolkit.gui.gizmo;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.element.Intersection;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.volume.Arrow;
import vsdk.toolkit.environment.scene.SimpleBody;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/** Verifies that ray-gizmo thickness follows the camera view, not JOGL. */
class RayGizmoViewThicknessTest
{
    private static final double EPS = 1.0e-9;

    @Test
    void perspectiveThickness_isNormalizedAgainstTheVerticalFov()
    {
        // 1. Arrange
        Camera camera = new Camera();
        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.setFov(60.0);

        // Action
        double firstViewThicknessScale = RayGizmo.calculateViewThicknessScale(camera);

        camera.setFov(30.0);
        double secondViewThicknessScale = RayGizmo.calculateViewThicknessScale(camera);

        // Assert
        assertThat(firstViewThicknessScale).isCloseTo(1.0, offset(EPS));
        assertThat(secondViewThicknessScale)
            .isCloseTo(Math.tan(Math.toRadians(15.0)) / Math.tan(Math.toRadians(30.0)),
                offset(EPS));
    }

    @Test
    void orthographicThickness_isInverseToTheZoom()
    {
        // 1. Arrange
        Camera camera = new Camera();
        camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        camera.setOrthogonalZoom(4.0);

        // Action
        double viewThicknessScale = RayGizmo.calculateViewThicknessScale(camera);

        // Assert
        assertThat(viewThicknessScale).isCloseTo(0.25, offset(EPS));
    }

    @Test
    void normalLength_occupiesTwentyPercentOfTheVisibleHeightAtTheHitDepth()
    {
        // 1. Arrange
        Camera camera = new Camera();
        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.setFov(60.0);
        camera.updateViewportResize(800, 400);
        camera.setPosition(new Vector3Dd(0, 0, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 1));
        double visibleHeight = 2.0 * 10.0 * Math.tan(Math.toRadians(30.0));

        // Action
        double length = RayGizmo.calculateVisibleNormalLength(camera,
            new Vector3Dd(0, 0, 10));

        // Assert
        assertThat(length).isCloseTo(0.20 * visibleHeight, offset(EPS));
    }

    @Test
    void missingRayLength_isTwiceTheVisibleNormalLength()
    {
        // 1. Arrange
        Camera camera = new Camera();
        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.setFov(60.0);
        camera.setPosition(new Vector3Dd(0, 0, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 1));
        Vector3Dd origin = new Vector3Dd(0, 0, 10);

        // Action
        double missingRayLength = RayGizmo.calculateMissingRayLength(camera, origin);
        double visibleNormalLength = RayGizmo.calculateVisibleNormalLength(camera, origin);

        // Assert
        assertThat(missingRayLength).isCloseTo(2.0 * visibleNormalLength, offset(EPS));
    }

    @Test
    void missingSceneRay_usesViewNormalizedWidthAndLength()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(null, 0);
        gizmo.setRay(new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1)), 0.0);
        gizmo.acquireSnapshot();

        Camera camera = new Camera();
        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.setFov(30.0);

        SimpleBody ray = gizmo.buildScene(camera).getSimpleBodies().get(0);
        double expected = RayGizmo.calculateViewThicknessScale(camera);

        // Action
        double missingLength = RayGizmo.calculateMissingRayLength(camera,
            new Vector3Dd(0, 0, 0));

        // Assert
        Arrow rayArrow = (Arrow)ray.getGeometry();

        assertThat(ray.getScale().x()).isCloseTo(expected, offset(EPS));
        assertThat(ray.getScale().y()).isCloseTo(expected, offset(EPS));
        assertThat(ray.getScale().z()).isCloseTo(1.0, offset(EPS));
        assertThat(rayArrow.getBaseLength()).isCloseTo(missingLength - 1.0, offset(EPS));
        assertThat(rayArrow.getHeadLength()).isCloseTo(1.0, offset(EPS));
    }

    @Test
    void intersectingRays_keepTheSameTipLengthWhileTheirShaftsReachTheHit()
    {
        // Action
        Arrow shortRay = buildIntersectingRayArrow(3.0);
        Arrow longRay = buildIntersectingRayArrow(9.0);

        // Assert
        assertThat(shortRay.getHeadLength()).isCloseTo(1.0, offset(EPS));
        assertThat(longRay.getHeadLength()).isCloseTo(1.0, offset(EPS));
        assertThat(shortRay.getBaseLength()).isCloseTo(2.0, offset(EPS));
        assertThat(longRay.getBaseLength()).isCloseTo(8.0, offset(EPS));
        assertThat(shortRay.getHeadRadius() / shortRay.getBaseRadius()).isCloseTo(
            longRay.getHeadRadius() / longRay.getBaseRadius(), offset(EPS));
    }

    private static Arrow buildIntersectingRayArrow(double hitDistance)
    {
        RayGizmo gizmo = new RayGizmo(ray -> new Intersection(hitDistance,
            new Vector3Dd(0, 0, hitDistance), new Vector3Dd(0, 1, 0)), 0);
        gizmo.setRay(new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1)), 0.0);
        gizmo.acquireSnapshot();
        return (Arrow)gizmo.buildScene(new Camera()).getSimpleBodies().get(0).getGeometry();
    }
}
