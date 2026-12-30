package vsdk.toolkit.environment.camera;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector4Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.gui.gizmo.TranslateGizmo;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the projection of world points to viewport pixels, and its use to
give the translate gizmo a finite apparent size.
 */
class CameraProjectionTest
{
    private static Camera createOrthogonalCamera()
    {
        Camera camera = new Camera();

        camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        camera.updateViewportResize(400, 400);
        camera.setPosition(new Vector3Dd(0, -5, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 5, 0));
        camera.updateVectors();
        return camera;
    }

    @Test
    void given_orthogonalCamera_when_projectingOrigin_then_returnsViewportCenter()
    {
        // 1. Arrange
        Camera camera = createOrthogonalCamera();

        // Action
        Vector3Dd projected = camera.projectPointUsingRayMethod(new Vector3Dd(0, 0, 0));

        // Assert
        assertThat(projected).isNotNull();
        assertThat(projected.x()).isCloseTo(200.0, offset(1.0e-6));
        assertThat(projected.y()).isCloseTo(200.0, offset(1.0e-6));
    }

    @Test
    void given_orthogonalCamera_when_projectingTwoPoints_then_theyDifferInPixels()
    {
        // 1. Arrange
        Camera camera = createOrthogonalCamera();
        Vector3Dd right = camera.getLeft().multiply(-1).normalized();

        // Action
        Vector3Dd a = camera.projectPointUsingRayMethod(new Vector3Dd(0, 0, 0));
        Vector3Dd b = camera.projectPointUsingRayMethod(right);

        // Assert
        assertThat(Vector3Dd.distance(a, b)).isGreaterThan(1.0);
    }

    @Test
    void given_translateGizmo_when_placedInView_then_hasFiniteApparentSize()
    {
        // 1. Arrange
        Camera camera = createOrthogonalCamera();
        TranslateGizmo gizmo = new TranslateGizmo(camera);

        // Action
        gizmo.setTransformationMatrix(new Matrix4x4d());

        // Assert
        assertThat(gizmo.getElements3dsmax()).isNotEmpty();
        assertThat(gizmo.getCurrentScale()).isFinite().isPositive();
    }

    @Test
    void given_perspectiveCamera_when_projectingFocusedPoint_then_returnsViewportCenter()
    {
        // 1. Arrange
        Camera camera = new Camera();

        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.updateViewportResize(400, 300);
        camera.setPosition(new Vector3Dd(0, -5, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
        camera.updateVectors();

        // Action
        Vector3Dd projected = camera.projectPoint(new Vector3Dd(0, 0, 0));

        // Assert
        assertThat(projected).isNotNull();
        assertThat(projected.x()).isCloseTo(200.0, offset(1.0e-6));
        assertThat(projected.y()).isCloseTo(150.0, offset(1.0e-6));
    }

    @Test
    void given_perspectiveCamera_when_projectingPointOutsideViewport_then_returnsNull()
    {
        // 1. Arrange
        Camera camera = new Camera();

        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.updateViewportResize(400, 300);
        camera.setPosition(new Vector3Dd(0, -5, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
        camera.updateVectors();

        // Action
        Vector3Dd projected = camera.projectPoint(new Vector3Dd(1000, 0, 0));

        // Assert
        assertThat(projected).isNull();
    }

    private static Camera createObliqueCamera(int projectionMode)
    {
        Camera camera = new Camera();

        camera.setProjectionMode(projectionMode);
        camera.setOrthogonalZoom(0.25);
        camera.setFov(70);
        camera.updateViewportResize(600, 200);
        camera.setPosition(new Vector3Dd(1, -5, 3));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(2, 1, 0));
        camera.updateVectors();
        return camera;
    }

    /// The whole viewport is projected, also when it is much wider than higher
    @ParameterizedTest
    @CsvSource({"4, 1, 0", "4, 599, 198", "4, 300, 100", "4, 599, 50", "5, 1, 0", "5, 599, 198",
        "5, 300, 100", "5, 599, 50"})
    void given_aPointOfAProjector_when_projecting_then_returnsItsPixel(int mode, int x, int y)
    {
        // 1. Arrange
        Camera camera = createObliqueCamera(mode);
        Ray ray = new CameraRaySampler(camera).generateRay(x, y);
        Vector3Dd point = ray.getOrigin().add(ray.getDirection().multiply(8));

        // Action
        Vector3Dd projected = camera.projectPoint(point);
        Vector3Dd projectedWithRay = camera.projectPointUsingRayMethod(point);

        // Assert
        // The projector of a pixel passes by its lower border
        assertThat(projected.x()).isCloseTo(x, offset(1.0e-6));
        assertThat(projected.y()).isCloseTo(y + 1, offset(1.0e-6));
        assertThat(Vector3Dd.distance(projected, projectedWithRay)).isCloseTo(0, offset(1.0e-6));
    }

    @ParameterizedTest
    @CsvSource({"4, -30, 50", "4, 650, 50", "4, 50, -30", "4, 50, 250", "5, -30, 50", "5, 650, 50",
        "5, 50, -30", "5, 50, 250"})
    void given_aPointOutsideTheViewport_when_projecting_then_onlyTheRayMethodReturnsIt(
        int mode, int x, int y)
    {
        // 1. Arrange
        Camera camera = createObliqueCamera(mode);
        Ray ray = new CameraRaySampler(camera).generateRay(x, y);
        Vector3Dd point = ray.getOrigin().add(ray.getDirection().multiply(8));

        // Action
        Vector3Dd projected = camera.projectPoint(point);
        Vector3Dd projectedWithRay = camera.projectPointUsingRayMethod(point);

        // Assert
        assertThat(projected).isNull();
        assertThat(projectedWithRay.x()).isCloseTo(x, offset(1.0e-6));
        assertThat(projectedWithRay.y()).isCloseTo(y + 1, offset(1.0e-6));
    }

    /// A point behind the eye does not give the pixel of the opposite one
    @Test
    void given_aPointNotInFrontOfThePerspectiveCamera_when_projecting_then_returnsNull()
    {
        // 1. Arrange
        Camera camera = createObliqueCamera(Camera.PROJECTION_MODE_PERSPECTIVE);
        Vector3Dd behind = camera.getPosition().subtract(camera.getFront().multiply(3));
        Vector3Dd aside = camera.getPosition().add(camera.getLeft());

        // Action
        Vector3Dd[] projected = {
            camera.projectPoint(behind), camera.projectPointUsingRayMethod(behind),
            camera.projectPoint(camera.getPosition()),
            camera.projectPointUsingRayMethod(camera.getPosition()),
            camera.projectPointUsingRayMethod(aside)};

        // Assert
        assertThat(projected).containsOnlyNulls();
    }

    @ParameterizedTest
    @CsvSource({"0, 0, -0.5, 0.5", "600, 200, 0.5, -0.5", "300, 100, 0, 0", "150, 50, -0.25, 0.25"})
    void given_aPixel_when_convertingToTheUnitSquare_then_bothMethodsAgree(
        double x, double y, double u, double v)
    {
        // 1. Arrange
        Camera camera = createObliqueCamera(Camera.PROJECTION_MODE_PERSPECTIVE);
        Vector3Dd pixel = new Vector3Dd(x, y, 0);

        // Action
        Vector3Dd point = camera.convertViewportPointToUnitSquare(pixel);
        Vector3Dd transformed = camera.viewport2UnitSquareTransform().multiply(pixel);

        // Assert
        assertThat(Vector3Dd.distance(point, new Vector3Dd(u, v, 0))).isCloseTo(0, offset(1.0e-12));
        assertThat(Vector3Dd.distance(transformed, point)).isCloseTo(0, offset(1.0e-12));
    }

    /// The projection matrix gives the normalized coordinates of the same pixel
    @ParameterizedTest
    @CsvSource({"4, 30, 50", "4, 450, 150", "5, 30, 50", "5, 450, 150"})
    void given_aPointOfAProjector_when_usingTheProjectionMatrix_then_itAgrees(int mode, int x, int y)
    {
        // 1. Arrange
        Camera camera = createObliqueCamera(mode);
        Ray ray = new CameraRaySampler(camera).generateRay(x, y);
        Vector3Dd point = ray.getOrigin().add(ray.getDirection().multiply(8));

        // Action
        Vector4Dd p = camera.calculateProjectionMatrix().multiply(new Vector4Dd(point)).dividedByW();

        // Assert
        assertThat((p.x() + 1)/2*600).isCloseTo(x, offset(1.0e-6));
        assertThat((1 - p.y())/2*200).isCloseTo(y + 1, offset(1.0e-6));
        assertThat(p.z()).isBetween(-1.0, 1.0);
    }
}
