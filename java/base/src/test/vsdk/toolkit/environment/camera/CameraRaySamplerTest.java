package vsdk.toolkit.environment.camera;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/camera/CameraRaySamplerTest.cpp`;
each test method has the name of its cpp test.
*/
class CameraRaySamplerTest
{
    private static final double PI = 3.14159265358979323846;

    private static void placeCamera(Camera camera, int projectionMode)
    {
        camera.setProjectionMode(projectionMode);
        camera.setOrthogonalZoom(0.25);
        camera.setFov(70);
        camera.updateViewportResize(600, 200);
        camera.setPosition(new Vector3Dd(1, -5, 3));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(2, 1, 0));
        camera.updateVectors();
    }

    private static void expectSameVector(Vector3Dd a, Vector3Dd b, double tolerance)
    {
        expectNear(a.x(), b.x(), tolerance);
        expectNear(a.y(), b.y(), tolerance);
        expectNear(a.z(), b.z(), tolerance);
    }

    /// The integer position is the lower left corner of the pixel
    @Test
    void IntegerPixelIsTheLowerLeftCornerOfThePixel()
    {
        // 1. Arrange
        final int[] modes = {Camera.PROJECTION_MODE_ORTHOGONAL, Camera.PROJECTION_MODE_PERSPECTIVE};

        for ( int mode = 0; mode < 2; mode++ ) {
            Camera camera = new Camera();
            placeCamera(camera, modes[mode]);
            final CameraRaySampler sampler = new CameraRaySampler(camera);

            // 2. Act
            final Ray corner = sampler.generateRay(17, 42);
            final Ray continuous = sampler.generateRay(17.0, 43.0);

            // 3. Assert
            expectEq(corner.getOrigin().x(), continuous.getOrigin().x());
            expectEq(corner.getOrigin().y(), continuous.getOrigin().y());
            expectEq(corner.getOrigin().z(), continuous.getOrigin().z());
            expectEq(corner.getDirection().x(), continuous.getDirection().x());
            expectEq(corner.getDirection().y(), continuous.getDirection().y());
            expectEq(corner.getDirection().z(), continuous.getDirection().z());
        }
    }

    /// A sampler of a camera and one of its snapshot give the same rays
    @Test
    void CameraAndSnapshotGiveTheSameRays()
    {
        // 1. Arrange
        final int[] modes = {Camera.PROJECTION_MODE_ORTHOGONAL, Camera.PROJECTION_MODE_PERSPECTIVE};

        for ( int mode = 0; mode < 2; mode++ ) {
            Camera camera = new Camera();
            placeCamera(camera, modes[mode]);
            CameraSnapshot snapshot = camera.exportToCameraSnapshot();

            // 2. Act
            final Ray fromCamera = new CameraRaySampler(camera).generateRay(123.25, 77.5);
            final Ray fromSnapshot = new CameraRaySampler(snapshot).generateRay(123.25, 77.5);

            // 3. Assert
            expectSameVector(fromCamera.getOrigin(), fromSnapshot.getOrigin(), 1.0e-12);
            expectSameVector(fromCamera.getDirection(), fromSnapshot.getDirection(), 1.0e-12);
        }
    }

    /// Center, edges and corners of the viewport, in perspective projection
    @Test
    void PerspectiveRaysSpanTheFieldOfView()
    {
        // 1. Arrange
        Camera camera = new Camera();
        placeCamera(camera, Camera.PROJECTION_MODE_PERSPECTIVE);
        final CameraRaySampler sampler = new CameraRaySampler(camera);
        final double tanHalfFov = Math.tan(35.0 * PI / 180.0);

        // 2. Act
        final Vector3Dd center = sampler.generateRay(300.0, 100.0).getDirection().normalized();
        final Vector3Dd top = sampler.generateRay(300.0, 0.0).getDirection();
        final Vector3Dd right = sampler.generateRay(600.0, 100.0).getDirection();

        // 3. Assert
        expectSameVector(center, camera.getFront(), 1.0e-12);
        expectSameVector(sampler.getFront(), camera.getFront(), 0.0);
        expectSameVector(sampler.getLeft(), camera.getLeft(), 0.0);
        expectSameVector(sampler.getUp(), camera.getUp(), 0.0);
        expectSameVector(sampler.getEyePosition(), camera.getPosition(), 0.0);
        expectNear(top.dotProduct(camera.getUp()) / top.dotProduct(camera.getFront()), tanHalfFov, 1.0e-12);
        expectNear(-right.dotProduct(camera.getLeft()) / right.dotProduct(camera.getFront()), 3.0 * tanHalfFov, 1.0e-12);
        expectNear(sampler.getViewPlaneHeight(), 2.0 * tanHalfFov, 1.0e-12);
        expectNear(sampler.getViewPlaneWidth(), 6.0 * tanHalfFov, 1.0e-12);
    }

    @Test
    void OrthogonalViewPlaneSize()
    {
        // 1. Arrange
        Camera camera = new Camera();
        placeCamera(camera, Camera.PROJECTION_MODE_ORTHOGONAL);
        final CameraRaySampler sampler = new CameraRaySampler(camera);

        // 2. Act
        final Vector3Dd left = sampler.generateRay(0.0, 100.0).getOrigin();
        final Vector3Dd right = sampler.generateRay(600.0, 100.0).getOrigin();
        final Vector3Dd top = sampler.generateRay(300.0, 0.0).getOrigin();
        final Vector3Dd bottom = sampler.generateRay(300.0, 200.0).getOrigin();

        // 3. Assert
        expectNear(right.subtract(left).length(), sampler.getViewPlaneWidth(), 1.0e-12);
        expectNear(top.subtract(bottom).length(), sampler.getViewPlaneHeight(), 1.0e-12);
    }

    /// projectDirection inverts generateRay(double, double), whatever the length
    /// of the direction
    @Test
    void ProjectDirectionInvertsGenerateRay()
    {
        // 1. Arrange
        Camera camera = new Camera();
        placeCamera(camera, Camera.PROJECTION_MODE_PERSPECTIVE);
        final CameraRaySampler sampler = new CameraRaySampler(camera);
        final double[][] positions = {{0.25, 0.25}, {599.5, 199.5}, {300.0, 100.0}, {17.25, 190.5}, {599.75, 0.5}};

        for ( int i = 0; i < 5; i++ ) {
            final Vector3Dd direction = sampler.generateRay(positions[i][0], positions[i][1]).getDirection().multiply(7.0);
            final double[] x = {-1.0};
            final double[] y = {-1.0};

            // 2. Act
            final boolean projected = sampler.projectDirection(direction, x, y);

            // 3. Assert
            expectTrue(projected);
            expectNear(x[0], positions[i][0], 1.0e-9);
            expectNear(y[0], positions[i][1], 1.0e-9);
        }
    }

    @Test
    void ProjectDirectionRejectsDirectionsOutsideTheView()
    {
        // 1. Arrange
        Camera camera = new Camera();
        placeCamera(camera, Camera.PROJECTION_MODE_PERSPECTIVE);
        final CameraRaySampler sampler = new CameraRaySampler(camera);
        final Vector3Dd outside = sampler.generateRay(650.0, 100.0).getDirection();
        final double[] x = {-1.0};
        final double[] y = {-1.0};

        // 2. Act & 3. Assert
        expectFalse(sampler.projectDirection(camera.getFront().multiply(-1.0), x, y));
        expectFalse(sampler.projectDirection(outside, x, y));
        expectEq(-1.0, x[0]);
        expectEq(-1.0, y[0]);

        Camera orthogonal = new Camera();
        placeCamera(orthogonal, Camera.PROJECTION_MODE_ORTHOGONAL);
        expectFalse(new CameraRaySampler(orthogonal).projectDirection(orthogonal.getFront(), x, y));
    }

    /// generateDirection is the ray direction scaled to unit depth
    @Test
    void GenerateDirectionHasUnitDepth()
    {
        // 1. Arrange
        Camera camera = new Camera();
        placeCamera(camera, Camera.PROJECTION_MODE_PERSPECTIVE);
        final CameraRaySampler sampler = new CameraRaySampler(camera);

        // 2. Act
        final Vector3Dd direction = sampler.generateDirection(17.25, 190.5);
        final Vector3Dd rayDirection = sampler.generateRay(17.25, 190.5).getDirection();

        // 3. Assert
        expectNear(direction.dotProduct(sampler.getFront()), 1.0, 1.0e-12);
        expectSameVector(direction, rayDirection.multiply(1.0 / rayDirection.dotProduct(sampler.getFront())), 1.0e-12);
        final Vector3Dd center = sampler.generateDirection(300.0, 100.0);
        expectSameVector(center, sampler.getFront(), 1.0e-12);
    }
}
