package vsdk.toolkit.gui.tangibleInterfaces;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Quaterniond;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.gizmo.InfinitePlaneGizmo;
import vsdk.toolkit.gui.gizmo.RayGizmo;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The poses of the marker groups, in the frame of the real camera, are mapped
to the frame of the virtual camera as a mirror: x and y are mirrored and
scaled by 4 times the depth scale (the middle of the frustum over 0.5), and
the depth is inverted (0.5 m maps to the middle of the frustum), clamped and
moved 14 units toward the camera. The default camera is at (0, -5, 1),
looking along +Y with +Z up and +X right; its frustum goes from 0.05 to 100,
so its depth scale is 100.05.

The ray of a ray gizmo is the -Y axis of the marker group, and its roll the
angle of the +Z axis of the group around the ray; the plane of a plane gizmo
has the +Z axis of the group as normal.
*/
class TangibleInterfaceGizmoMapperTest
{
    private static final double DEPTH_SCALE = 100.05;
    private static final double HALF = Math.sqrt(0.5);

    private static TangibleInterfaceEvent event(Vector3Dd position, Quaterniond rotation)
    {
        return new TangibleInterfaceEvent("rayCube", position, rotation);
    }

    private static Quaterniond identity()
    {
        return new Quaterniond(new Vector3Dd(0, 0, 0), 1);
    }

    private static void expectVector(Vector3Dd actual, double x, double y, double z)
    {
        assertThat(actual.x()).isCloseTo(x, within(1e-9));
        assertThat(actual.y()).isCloseTo(y, within(1e-9));
        assertThat(actual.z()).isCloseTo(z, within(1e-9));
    }

    @Test
    void given_markerPositions_when_mappingThemToARay_then_mirrorThemAndInvertTheirDepth()
    {
        // 1. Arrange
        Camera camera = new Camera();
        TangibleInterfaceEvent2RayGizmoMapper mapper = new TangibleInterfaceEvent2RayGizmoMapper(camera);
        Vector3Dd[] positions = {
            new Vector3Dd(0, 0, 0.5),      // the middle of the frustum
            new Vector3Dd(0.1, -0.2, 0.25), // twice as deep, mirrored
            new Vector3Dd(0, 0, 0.01),     // clamped at 2.5 times the depth scale
            new Vector3Dd(0, 0, 100)       // behind the camera, by the offset
        };
        double middle = DEPTH_SCALE / 2;
        double[][] expected = {
            {0, -5 + middle - 14, 1},
            {-0.1 * 4 * DEPTH_SCALE, -5 + 2 * middle - 14, 1 + 0.2 * 4 * DEPTH_SCALE},
            {0, -5 + 2.5 * DEPTH_SCALE - 14, 1},
            {0, -5 + DEPTH_SCALE * 0.25 / 100 - 14, 1}
        };

        for ( int i = 0; i < positions.length; i++ ) {
            RayGizmo gizmo = new RayGizmo(ray -> null, 0);

            // Action
            mapper.map(event(positions[i], identity()), gizmo);

            // Assert
            Ray ray = gizmo.acquireSnapshot().rays().get(0);
            expectVector(ray.getOrigin(), expected[i][0], expected[i][1], expected[i][2]);
            expectVector(ray.getDirection(), 0, 0, -1);
        }
    }

    @Test
    void given_markerRotations_when_mappingThemToARay_then_rotateItsDirectionAndRoll()
    {
        // 1. Arrange
        Camera camera = new Camera();
        TangibleInterfaceEvent2RayGizmoMapper mapper = new TangibleInterfaceEvent2RayGizmoMapper(camera);
        Quaterniond[] rotations = {
            identity(),
            new Quaterniond(new Vector3Dd(HALF, 0, 0), HALF), // 90 degrees around X
            new Quaterniond(new Vector3Dd(0, HALF, 0), HALF)  // 90 degrees around Y
        };
        double[][] directions = {{0, 0, -1}, {0, -1, 0}, {0, 0, -1}};
        double[] rolls = {-Math.PI / 2, Math.PI, 0};

        for ( int i = 0; i < rotations.length; i++ ) {
            RayGizmo gizmo = new RayGizmo(ray -> null, 0);

            // Action
            mapper.map(event(new Vector3Dd(0, 0, 0.5), rotations[i]), gizmo);

            // Assert
            RayGizmo.RaySnapshot snapshot = gizmo.acquireSnapshot();
            Vector3Dd direction = snapshot.rays().get(0).getDirection();
            expectVector(direction, directions[i][0], directions[i][1], directions[i][2]);
            assertThat(snapshot.rotationAngleInRadians()).as("rotation %d", i)
                .isCloseTo(rolls[i], within(1e-9));
        }
    }

    @Test
    void given_markerPoses_when_mappingThemToAPlane_then_itsNormalIsTheGroupZAxis()
    {
        // 1. Arrange
        Camera camera = new Camera();
        TangibleInterfaceEvent2InfinitePlaneGizmoMapper mapper =
            new TangibleInterfaceEvent2InfinitePlaneGizmoMapper(camera);
        Quaterniond[] rotations = {
            identity(),
            new Quaterniond(new Vector3Dd(HALF, 0, 0), HALF),
            new Quaterniond(new Vector3Dd(0, HALF, 0), HALF)
        };
        double[][] normals = {{0, 1, 0}, {0, 0, -1}, {1, 0, 0}};

        for ( int i = 0; i < rotations.length; i++ ) {
            InfinitePlaneGizmo gizmo = new InfinitePlaneGizmo();

            // Action
            mapper.map(event(new Vector3Dd(0.1, -0.2, 0.25), rotations[i]), gizmo);

            // Assert
            InfinitePlaneGizmo.PlaneSnapshot snapshot = gizmo.acquireSnapshot();
            // The plane is placed as the ray of the same pose
            expectVector(snapshot.point(), -0.1 * 4 * DEPTH_SCALE, -5 + DEPTH_SCALE - 14,
                         1 + 0.2 * 4 * DEPTH_SCALE);
            expectVector(snapshot.normal(), normals[i][0], normals[i][1], normals[i][2]);
        }
    }

    @Test
    void given_noEventOrGizmo_when_mappingToAPlane_then_nothingChanges()
    {
        // 1. Arrange
        TangibleInterfaceEvent2InfinitePlaneGizmoMapper mapper =
            new TangibleInterfaceEvent2InfinitePlaneGizmoMapper(new Camera());
        InfinitePlaneGizmo gizmo = new InfinitePlaneGizmo();

        // Action
        mapper.map(null, gizmo);
        mapper.map(event(new Vector3Dd(0, 0, 0.5), identity()), null);

        // Assert
        assertThat(gizmo.acquireSnapshot()).isNull();
    }
}
