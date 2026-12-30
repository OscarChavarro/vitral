package vsdk.toolkit.render;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.media.calligraphic.Calligraphic2DBuffer;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the projection of segments and points to the normalized device
coordinates of a camera.
*/
class ClipSpaceLineProjectorTest
{
    private static final double EPS = 1.0e-6;

    private static Camera createCamera()
    {
        Camera camera = new Camera();

        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        camera.updateViewportResize(400, 400);
        camera.setPosition(new Vector3Dd(10, 0, 0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
        camera.updateVectors();
        return camera;
    }

    @Test
    void given_segmentInFrontOfTheCamera_when_projected_then_isAdded()
    {
        // 1. Arrange
        ClipSpaceLineProjector projector = new ClipSpaceLineProjector(createCamera());
        Calligraphic2DBuffer lines = new Calligraphic2DBuffer();

        // Action
        boolean added = projector.addSegment(lines, new Vector3Dd(0, 0, 0),
            new Vector3Dd(0, 0, 1));

        // Assert
        assertThat(added).isTrue();
        assertThat(lines.getNumLines()).isEqualTo(1);
        Vector3Dd[] line = lines.get2DLine(0);
        // The origin is at the center of the image
        assertThat(line[0].x()).isCloseTo(0.0, offset(EPS));
        assertThat(line[0].y()).isCloseTo(0.0, offset(EPS));
        assertThat(line[1].y()).isGreaterThan(0.0);
    }

    @Test
    void given_segmentBehindTheCamera_when_projected_then_isNotAdded()
    {
        // 1. Arrange
        ClipSpaceLineProjector projector = new ClipSpaceLineProjector(createCamera());
        Calligraphic2DBuffer lines = new Calligraphic2DBuffer();

        // Action
        boolean added = projector.addSegment(lines,
            new Matrix4x4d().withTranslation(new Vector3Dd(20, 0, 0)),
            new Vector3Dd(0, 0, 0), new Vector3Dd(0, 1, 0));

        // Assert
        assertThat(added).isFalse();
        assertThat(lines.getNumLines()).isZero();
    }

    @Test
    void given_points_when_projected_then_onlyVisibleOnesAreAddedAsDegenerateSegments()
    {
        // 1. Arrange
        ClipSpaceLineProjector projector = new ClipSpaceLineProjector(createCamera());
        Calligraphic2DBuffer lines = new Calligraphic2DBuffer();

        // Action
        boolean visible = projector.addPoint(lines, new Vector3Dd(0, 0, 0));
        boolean hidden = projector.addPoint(lines, new Vector3Dd(20, 0, 0));

        // Assert
        assertThat(visible).isTrue();
        assertThat(hidden).isFalse();
        assertThat(lines.getNumLines()).isEqualTo(1);
        Vector3Dd[] line = lines.get2DLine(0);
        assertThat(Vector3Dd.distance(line[0], line[1])).isLessThan(EPS);
    }
}
