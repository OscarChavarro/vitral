package vsdk.toolkit.environment.camera;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera.ClippedLine3DResult;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The camera is at the origin looking to +y, with a field of view of 90 degrees:
its view volume is |x| < 2y, |z| < y, 1 < y < 10.
*/
class CameraClippingTest
{
    private static final double TOLERANCE = 1.0e-4;

    private static Camera camera()
    {
        final Camera camera = new Camera();

        camera.setPosition(new Vector3Dd(0, 0, 0));
        camera.setFov(90);
        camera.setNearPlaneDistance(1);
        camera.setFarPlaneDistance(10);
        camera.updateViewportResize(200, 100);
        return camera;
    }

    private static Vector3Dd v(double x, double y, double z)
    {
        return new Vector3Dd(x, y, z);
    }

    private static ClippedLine3DResult clip(Camera camera, boolean canonic, Vector3Dd p0, Vector3Dd p1)
    {
        if ( !canonic ) {
            return camera.clipLineCohenSutherlandPlanes(p0, p1);
        }
        final ClippedLine3DResult r = camera.clipLineCohenSutherlandCanonicVolume(p0, p1);
        return new ClippedLine3DResult(r.accepted(),
            camera.getNormalizingTransformation().inverse().multiply(r.clipped0()),
            camera.getNormalizingTransformation().inverse().multiply(r.clipped1()));
    }

    private static void expectPoint(Vector3Dd actual, double x, double y, double z)
    {
        assertThat(Vector3Dd.distance(actual, v(x, y, z))).isCloseTo(0, within(TOLERANCE));
    }

    @ParameterizedTest
    @CsvSource({
        "inside,      -1, 3, 0,   1, 5, 1,    -1, 3, 0,   1, 5, 1",
        "right,        0, 4, 0,  20, 4, 0,     0, 4, 0,   8, 4, 0",
        "left,         0, 4, 0, -20, 4, 0,     0, 4, 0,  -8, 4, 0",
        "up,           0, 4, 0,   0, 4, 9,     0, 4, 0,   0, 4, 4",
        "down,         0, 4, 0,   0, 4, -9,    0, 4, 0,   0, 4, -4",
        "far,          0, 4, 0,   0, 50, 0,    0, 4, 0,   0, 10, 0",
        "near,         0, 4, 0,   0, 0, 0,     0, 4, 0,   0, 1, 0",
        "behind,       0, 4, 0,   0, -7, 0,    0, 4, 0,   0, 1, 0",
        "both sides, -20, 4, 1,  20, 4, 1,    -8, 4, 1,   8, 4, 1",
        "near to far,  0, -3, 0,  0, 30, 0,    0, 1, 0,   0, 10, 0",
        "up to down,   1, 5, 30,  1, 5, -30,   1, 5, 5,   1, 5, -5"})
    void given_aVisibleLine_when_clipping_then_itGivesItsVisibleSegment(String name,
        double x0, double y0, double z0, double x1, double y1, double z1,
        double cx0, double cy0, double cz0, double cx1, double cy1, double cz1)
    {
        // 1. Arrange
        final Camera camera = camera();

        for ( boolean canonic : new boolean[] {false, true} ) {
            // Action
            final ClippedLine3DResult line = clip(camera, canonic, v(x0, y0, z0), v(x1, y1, z1));
            final ClippedLine3DResult reversed = clip(camera, canonic, v(x1, y1, z1), v(x0, y0, z0));

            // Assert
            assertThat(line.accepted()).as(name).isTrue();
            expectPoint(line.clipped0(), cx0, cy0, cz0);
            expectPoint(line.clipped1(), cx1, cy1, cz1);
            assertThat(reversed.accepted()).as(name).isTrue();
            expectPoint(reversed.clipped0(), cx1, cy1, cz1);
            expectPoint(reversed.clipped1(), cx0, cy0, cz0);
        }
    }

    @ParameterizedTest
    @CsvSource({
        "right,       20, 4, 0,   30, 5, 0",
        "behind,       0, -4, 0,   1, -5, 0",
        "beyond,       0, 14, 0,   1, 15, 0",
        "under,        0, 4, -8,   1, 5, -9",
        "near corner,  1, 0.5, 0,  5, 1.5, 0",
        "far corner,   27, 8, 0,   17, 12, 0",
        "one point,   20, 4, 0,   20, 4, 0"})
    void given_anInvisibleLine_when_clipping_then_itIsNotAccepted(String name,
        double x0, double y0, double z0, double x1, double y1, double z1)
    {
        // 1. Arrange
        final Camera camera = camera();

        for ( boolean canonic : new boolean[] {false, true} ) {
            // Action
            final ClippedLine3DResult line = clip(camera, canonic, v(x0, y0, z0), v(x1, y1, z1));

            // Assert
            assertThat(line.accepted()).as(name).isFalse();
        }
    }

    /// A line which leaves the view volume from its border has no visible segment
    @Test
    void given_aLineTouchingTheVolume_when_clippingWithPlanes_then_itDoesNotFail()
    {
        // 1. Arrange
        final Camera camera = camera();

        // Action
        final ClippedLine3DResult line =
            camera.clipLineCohenSutherlandPlanes(v(0, 10 + 5.0e-7, 0), v(0, 20, 0));

        // Assert
        assertThat(line.accepted()).isFalse();
    }

    /// The transformation used to be the one previous to the changes
    @Test
    void given_aChangedCamera_when_clippingWithTheCanonicVolume_then_itUsesTheChanges()
    {
        // 1. Arrange
        final Camera camera = camera();
        camera.setPosition(v(100, 0, 0));

        // Action
        final ClippedLine3DResult line =
            camera.clipLineCohenSutherlandCanonicVolume(v(99, 3, 0), v(101, 3, 0));

        // Assert
        assertThat(line.accepted()).isTrue();
    }

    /// The canonical view volume has its near plane at z = 0 and its eye at z = 1
    @ParameterizedTest
    @ValueSource(doubles = {0.05, 1, 4})
    void given_anyNearPlane_when_normalizing_then_theVolumeIsTheCanonicalOne(double near)
    {
        // 1. Arrange
        final Camera camera = camera();
        camera.setNearPlaneDistance(near);
        camera.updateVectors();

        // Action
        final Vector3Dd eye = camera.getNormalizingTransformation().multiply(v(0, 0, 0));
        final Vector3Dd nearCorner =
            camera.getNormalizingTransformation().multiply(v(2*near, near, near));
        final Vector3Dd farCorner =
            camera.getNormalizingTransformation().multiply(v(-20, 10, -10));

        // Assert
        expectPoint(eye, 0, 0, 1);
        expectPoint(nearCorner, 1, 1, 0);
        expectPoint(farCorner, -10/near, -10/near, 1 - 10/near);
    }

    @Test
    void given_aNearPlaneAtTheEye_when_updating_then_theTransformationIsFinite()
    {
        // 1. Arrange
        final Camera camera = camera();
        camera.setNearPlaneDistance(0);

        // Action
        camera.updateVectors();

        // Assert
        expectPoint(camera.getNormalizingTransformation().multiply(v(4, 4, 4)), 2, 4, -3);
    }

    @ParameterizedTest
    @ValueSource(ints = {Camera.PROJECTION_MODE_PERSPECTIVE, Camera.PROJECTION_MODE_ORTHOGONAL})
    void given_aPixel_when_calculatingItsPlanes_then_theyContainItsProjector(int projectionMode)
    {
        // 1. Arrange
        final Camera camera = camera();
        camera.setPosition(v(1, 2, 3));
        camera.setFocusedPositionMaintainingOrthogonality(v(4, 0, 2));
        camera.setProjectionMode(projectionMode);
        camera.setOrthogonalZoom(0.5);
        camera.updateVectors();

        for ( int[] pixel : new int[][] {{0, 0}, {30, 20}, {100, 49}, {170, 49}, {199, 99}} ) {
            final Ray ray = new CameraRaySampler(camera).generateRay(pixel[0], pixel[1]);
            final Vector3Dd p = ray.getOrigin().add(ray.getDirection().multiply(7));

            // Action
            final InfinitePlane u = camera.calculateUPlaneAtPixel(pixel[0], pixel[1]);
            final InfinitePlane v = camera.calculateVPlaneAtPixel(pixel[0], pixel[1]);

            // Assert
            assertThat(u.pointDistance(p)).isCloseTo(0, within(1.0e-9));
            assertThat(v.pointDistance(p)).isCloseTo(0, within(1.0e-9));
        }
    }

    @ParameterizedTest
    @ValueSource(ints = {Camera.PROJECTION_MODE_PERSPECTIVE, Camera.PROJECTION_MODE_ORTHOGONAL})
    void given_aCamera_when_gettingItsBoundingPlanes_then_theyPointOutwards(int projectionMode)
    {
        // 1. Arrange
        final Camera camera = camera();
        camera.setProjectionMode(projectionMode);
        final Vector3Dd center = v(0, 5, 0);

        // Action
        final InfinitePlane[] planes = camera.getBoundingPlanes();

        // Assert
        assertThat(planes).hasSize(6);
        for ( InfinitePlane plane : planes ) {
            assertThat(plane.doContainmentTestHalfSpace(center, 1.0e-6))
                .isEqualTo(InfinitePlane.INSIDE);
        }
    }

    @ParameterizedTest
    @CsvSource({"0, 5, 0, true", "0, 20, 0, false", "0, -5, 0, false", "30, 5, 0, false",
        "-30, 5, 0, false", "0, 5, 9, false", "0, 5, -9, false", "10.5, 5, 0, true"})
    void given_aBox_when_testingItsVisibility_then_itDependsOnTheViewVolume(
        double x, double y, double z, boolean expected)
    {
        // 1. Arrange
        final Camera camera = camera();
        final Vector3Dd[] corners = new Vector3Dd[8];
        for ( int i = 0; i < 8; i++ ) {
            corners[i] = v(x + (i & 1)*2 - 1, y + (i & 2) - 1, z + (i & 4)/2.0 - 1);
        }

        // Action
        final boolean visible = camera.boundingConvexPolyhedraIsVisible(corners);

        // Assert
        assertThat(visible).isEqualTo(expected);
    }
}
