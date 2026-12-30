package vsdk.toolkit.gui.gizmo;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.viewport.ViewportElementScaler;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the size, line width and line geometry of the translate gizmo,
independently of any rendering technology.
 */
class TranslateGizmoTest
{
    private static final double EPS = 1.0e-6;

    private static Camera createPerspectiveCamera()
    {
        Camera camera = new Camera();

        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.updateViewportResize(400, 400);
        camera.setPosition(new Vector3Dd(5, -6, 4));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
        camera.updateVectors();
        return camera;
    }

    private static ViewportElementScaler createScaler(int width, int height)
    {
        ViewportElementScaler scaler = new ViewportElementScaler();

        scaler.setScreenResolution(width, height);
        return scaler;
    }

    @Test
    void given_legacyResolution_when_applyScale_then_keepsDesignedSizeAndWidth()
    {
        // 1. Arrange
        TranslateGizmo gizmo = new TranslateGizmo(createPerspectiveCamera());

        // Action
        gizmo.applyScale(createScaler(1024, 768));

        // Assert
        assertThat(gizmo.getApparentSizeInPixels()).isEqualTo(100);
        assertThat(gizmo.getLineWidth()).isCloseTo(1.0, offset(EPS));
    }

    @Test
    void given_highResolution_when_applyScale_then_sizeAndWidthAreDoubled()
    {
        // 1. Arrange
        TranslateGizmo gizmo = new TranslateGizmo(createPerspectiveCamera());

        // Action
        gizmo.applyScale(createScaler(2560, 1600));

        // Assert
        assertThat(gizmo.getApparentSizeInPixels()).isEqualTo(200);
        assertThat(gizmo.getLineWidth()).isCloseTo(2.0, offset(EPS));
    }

    @Test
    void given_userChosenBaseSize_when_applyScaleRepeatedly_then_baseSizeIsKept()
    {
        // 1. Arrange
        TranslateGizmo gizmo = new TranslateGizmo(createPerspectiveCamera());
        ViewportElementScaler scaler = createScaler(2560, 1600);

        // Action
        gizmo.setBaseApparentSizeInPixels(150);
        gizmo.applyScale(scaler);
        gizmo.applyScale(scaler);

        // Assert
        assertThat(gizmo.getBaseApparentSizeInPixels()).isEqualTo(150);
        assertThat(gizmo.getApparentSizeInPixels()).isEqualTo(300);
    }

    @Test
    void given_invalidValues_when_set_then_areIgnored()
    {
        // 1. Arrange
        TranslateGizmo gizmo = new TranslateGizmo(createPerspectiveCamera());

        // Action
        gizmo.setLineWidth(0);
        gizmo.setLineWidth(-1);
        gizmo.setBaseApparentSizeInPixels(0);

        // Assert
        assertThat(gizmo.getLineWidth()).isCloseTo(1.0, offset(EPS));
        assertThat(gizmo.getBaseApparentSizeInPixels()).isEqualTo(100);
    }

    @Test
    void given_gizmoInView_when_gettingLines_then_axesAndPlaneSegmentsAreGiven()
    {
        // 1. Arrange
        Camera camera = createPerspectiveCamera();
        TranslateGizmo gizmo = new TranslateGizmo(camera);

        // Action
        gizmo.setTransformationMatrix(new Matrix4x4d());
        ArrayList<TranslateGizmoLineSegment> lines = gizmo.getLineSegments();

        // Assert
        // 3 axis shafts and 6 plane handle segments
        assertThat(lines).hasSize(9);
        for ( TranslateGizmoLineSegment line : lines ) {
            assertThat(Vector3Dd.distance(line.start(), line.end())).isGreaterThan(0.0);
        }
    }

    @Test
    void given_lineWidthInPixels_when_buildingStrip_then_widthMatchesPixelsAndFacesCamera()
    {
        // 1. Arrange
        Camera camera = createPerspectiveCamera();
        TranslateGizmo gizmo = new TranslateGizmo(camera);

        gizmo.applyScale(createScaler(2560, 1600));
        gizmo.setTransformationMatrix(new Matrix4x4d());
        TranslateGizmoLineSegment line = gizmo.getLineSegments().get(0);

        // Action
        Vector3Dd[] strip = gizmo.buildLineStrip(line);

        // Assert
        Vector3Dd across = strip[0].subtract(strip[1]);
        Vector3Dd along = line.end().subtract(line.start()).normalized();
        double pixelsPerUnit = gizmo.getApparentSizeInPixels() / gizmo.getCurrentScale();
        Vector3Dd toEye = camera.getPosition().subtract(line.start());

        assertThat(strip).hasSize(4);
        assertThat(across.length() * pixelsPerUnit).isCloseTo(gizmo.getLineWidth(), offset(EPS));
        assertThat(across.dotProduct(along)).isCloseTo(0.0, offset(EPS));
        assertThat(across.normalized().dotProduct(toEye.normalized())).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_zeroLengthLine_when_buildingStrip_then_returnsNull()
    {
        // 1. Arrange
        TranslateGizmo gizmo = new TranslateGizmo(createPerspectiveCamera());
        gizmo.setTransformationMatrix(new Matrix4x4d());
        TranslateGizmoLineSegment line = gizmo.getLineSegments().get(0);

        // Action
        TranslateGizmoLineSegment degenerate =
            new TranslateGizmoLineSegment(line.start(), line.start(), line.color());
        Vector3Dd[] strip = gizmo.buildLineStrip(degenerate);

        // Assert
        assertThat(strip).isNull();
    }
}
