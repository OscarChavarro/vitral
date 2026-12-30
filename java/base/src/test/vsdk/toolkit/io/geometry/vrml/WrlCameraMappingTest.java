package vsdk.toolkit.io.geometry.vrml;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class WrlCameraMappingTest
{
    /**
    VRML is Y up, VITRAL Z up: +90 degrees about X
    */
    private static Matrix4x4d yUpToZUp()
    {
        return new Matrix4x4d().axisRotation(Math.PI / 2.0, new Vector3Dd(1, 0, 0));
    }

    private static void expectNear(Vector3Dd a, Vector3Dd b)
    {
        expectNear(a, b, TOLERANCE);
    }

    private static void expectNear(Vector3Dd a, Vector3Dd b, double tolerance)
    {
        assertThat(a.x()).isCloseTo(b.x(), within(tolerance));
        assertThat(a.y()).isCloseTo(b.y(), within(tolerance));
        assertThat(a.z()).isCloseTo(b.z(), within(tolerance));
    }

    private static final double TOLERANCE = 1e-12;

    @Test
    void DefaultViewpointIsTheDefaultVitralView()
    {
        Camera camera = new Camera();
        WrlCameraMapping.applyViewpoint(new Vector3Dd(0, 0, 10), new Vector3Dd(0, 0, 1), 0.0,
            WrlCameraMapping.getDefaultFieldOfView(), yUpToZUp(), camera);
        expectNear(camera.getPosition(), new Vector3Dd(0, -10, 0));
        expectNear(camera.getFront(), new Vector3Dd(0, 1, 0));
        expectNear(camera.getUp(), new Vector3Dd(0, 0, 1));
        expectNear(camera.getLeft(), new Vector3Dd(-1, 0, 0));
        assertThat(camera.getFov()).isCloseTo(45.0, within(1e-4));
    }

    @Test
    void CameraViewpointCameraRoundTrip()
    {
        Matrix4x4d toVitral = yUpToZUp();
        Matrix4x4d toVrml = toVitral.inverse();
        int count = 0;
        for ( double ax = -1.0; ax <= 1.0; ax += 0.5 ) {
            for ( double ay = -1.0; ay <= 1.0; ay += 0.5 ) {
                for ( double angle = 0.0; angle <= Math.PI + 1e-9; angle += Math.PI / 6.0 ) {
                    Vector3Dd axis = new Vector3Dd(ax, ay, 0.7);
                    Camera first = new Camera();
                    first.updateViewportResize(640, 480);
                    WrlCameraMapping.applyViewpoint(new Vector3Dd(ax, ay, 3), axis, angle, 0.6, toVitral, first);

                    Vector3Dd[] position = {new Vector3Dd()};
                    Vector3Dd[] outAxis = {new Vector3Dd()};
                    double[] outAngle = {0.0};
                    double[] fieldOfView = {0.0};
                    WrlCameraMapping.computeViewpoint(first, toVrml, position, outAxis, outAngle, fieldOfView);
                    assertThat(outAxis[0].length()).isCloseTo(1.0, within(TOLERANCE));
                    assertThat(outAngle[0]).isGreaterThanOrEqualTo(0.0);
                    assertThat(outAngle[0]).isLessThanOrEqualTo(Math.PI + TOLERANCE);
                    assertThat(fieldOfView[0]).isCloseTo(0.6, within(TOLERANCE));
                    expectNear(position[0], new Vector3Dd(ax, ay, 3));

                    Camera second = new Camera();
                    second.updateViewportResize(640, 480);
                    WrlCameraMapping.applyViewpoint(position[0], outAxis[0], outAngle[0], fieldOfView[0], toVitral, second);
                    expectNear(second.getFront(), first.getFront(), 1e-9);
                    expectNear(second.getUp(), first.getUp(), 1e-9);
                    expectNear(second.getLeft(), first.getLeft(), 1e-9);
                    count++;
                }
            }
        }
        assertThat(count).isEqualTo(175);
    }

    /**
    An upside down view: half a turn about the view direction, where an axis from a cross product vanishes
    */
    @Test
    void UpsideDownCameraHasAHalfTurn()
    {
        Camera camera = new Camera();
        camera.setPosition(new Vector3Dd(0, 0, 5));
        camera.setFocusedPositionDirect(new Vector3Dd(0, 0, 4));
        camera.setUpDirect(new Vector3Dd(0, -1, 0));
        camera.setLeftDirect(new Vector3Dd(0, -1, 0).crossProduct(new Vector3Dd(0, 0, -1)));
        camera.updateVectors();
        Vector3Dd[] position = {new Vector3Dd()};
        Vector3Dd[] axis = {new Vector3Dd()};
        double[] angle = {0.0};
        double[] fieldOfView = {0.0};
        WrlCameraMapping.computeViewpoint(camera, new Matrix4x4d(), position, axis, angle, fieldOfView);
        assertThat(angle[0]).isCloseTo(Math.PI, within(TOLERANCE));
        assertThat(Math.abs(axis[0].z())).isCloseTo(1.0, within(TOLERANCE));

        Camera back = new Camera();
        WrlCameraMapping.applyViewpoint(position[0], axis[0], angle[0], fieldOfView[0], new Matrix4x4d(), back);
        expectNear(back.getUp(), new Vector3Dd(0, -1, 0));
        expectNear(back.getFront(), new Vector3Dd(0, 0, -1));
    }

    /**
    fieldOfView is the angle of the smaller side: the width for a portrait viewport
    */
    @Test
    void FieldOfViewTakesTheSmallerSide()
    {
        assertThat(WrlCameraMapping.verticalDegrees(Math.PI / 2.0, 2.0)).isCloseTo(90.0, within(TOLERANCE));
        double portrait = WrlCameraMapping.verticalDegrees(Math.PI / 2.0, 0.5);
        assertThat(Math.tan(portrait * Math.PI / 360.0) * 0.5).isCloseTo(1.0, within(TOLERANCE));
        assertThat(WrlCameraMapping.fieldOfViewOf(portrait, 0.5)).isCloseTo(Math.PI / 2.0, within(TOLERANCE));

        Camera camera = new Camera();
        camera.updateViewportResize(300, 600);
        WrlCameraMapping.applyViewpoint(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1), 0.0, 1.0, new Matrix4x4d(), camera);
        assertThat(camera.getFov()).isCloseTo(WrlCameraMapping.verticalDegrees(1.0, 0.5), within(TOLERANCE));
        assertThat(camera.getFov()).isGreaterThan(1.0 * 180.0 / Math.PI);
    }

    /**
    A scaled and sheared parent keeps the view direction of the transformed axes, orthonormal
    */
    @Test
    void ScaledPlacementGivesAnOrthonormalCamera()
    {
        Matrix4x4d placement = new Matrix4x4d().scale(2, 1, 0.5).multiply(new Matrix4x4d().axisRotation(0.3, new Vector3Dd(1, 1, 0)));
        Camera camera = new Camera();
        WrlCameraMapping.applyViewpoint(new Vector3Dd(1, 2, 3), new Vector3Dd(0, 1, 0), 0.4, 0.8, placement, camera);
        assertThat(camera.getFront().dotProduct(camera.getUp())).isCloseTo(0.0, within(TOLERANCE));
        assertThat(camera.getFront().dotProduct(camera.getLeft())).isCloseTo(0.0, within(TOLERANCE));
        assertThat(camera.getUp().length()).isCloseTo(1.0, within(TOLERANCE));
        expectNear(camera.getPosition(), placement.multiply(new Vector3Dd(1, 2, 3)));
        Vector3Dd expectedFront = placement.multiply(
            new Matrix4x4d().axisRotation(0.4, new Vector3Dd(0, 1, 0)).multiply(new Vector3Dd(0, 0, -1))).normalized();
        expectNear(camera.getFront(), expectedFront);
    }
}
