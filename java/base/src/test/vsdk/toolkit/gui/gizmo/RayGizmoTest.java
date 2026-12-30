package vsdk.toolkit.gui.gizmo;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.element.Intersection;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the state of a `RayGizmo`: the ray given by its source, the
reflections computed with the intersection callback, and the scene that
represents them.
*/
class RayGizmoTest
{
    private static final double EPS = 1.0e-9;

    /**
    Intersection with a corridor between the planes z = 0 and z = 2, which ends
    at x = 4.
    */
    private static Intersection hitCorridor(Ray ray)
    {
        Vector3Dd o = ray.getOrigin();
        Vector3Dd d = ray.getDirection();

        if ( Math.abs(d.z()) < EPS ) {
            return null;
        }
        double t = d.z() < 0 ? -o.z() / d.z() : (2 - o.z()) / d.z();
        Vector3Dd p = o.add(d.multiply(t));

        if ( p.x() > 4 ) {
            return null;
        }
        return new Intersection(t, p, new Vector3Dd(0, 0, d.z() < 0 ? 1 : -1));
    }

    /// An intersection whose normal is not known
    private static Intersection hitWithoutNormal(Ray ray)
    {
        return new Intersection(1, ray.getOrigin(), new Vector3Dd(0, 0, 0));
    }

    /// Number of rays of the gizmo after giving it one that bounces in the corridor
    private static int countRays(RayGizmo gizmo)
    {
        gizmo.setRay(new Ray(new Vector3Dd(0, 0, 1), new Vector3Dd(1, 0, -1)), 0.0);
        return gizmo.acquireSnapshot().rays().size();
    }

    private static double colorDistance(SimpleBody body, ColorRgb color)
    {
        return body.getMaterial().getDiffuse().distance(color);
    }

    @Test
    void given_aNewGizmo_when_reading_then_pointsUpFromTheOrigin()
    {
        // Action
        RayGizmo gizmo = new RayGizmo(null, 3);

        // Assert
        assertThat(gizmo.getPosition().length()).isCloseTo(0.0, offset(EPS));
        assertThat(gizmo.getDirection().distance(new Vector3Dd(0, 0, 1))).isCloseTo(0.0, offset(EPS));
        assertThat(gizmo.getRotationAngleInRadians()).isCloseTo(0.0, offset(EPS));
        assertThat(gizmo.getMaxNumOfReflections()).isEqualTo(3);
        assertThat(gizmo.isVisible()).isTrue();
        assertThat(gizmo.acquireSnapshot()).isNull();
        assertThat(gizmo.getCurrentSnapshot()).isNull();
        assertThat(gizmo.getBody().getGeometry()).isEqualTo(gizmo.getArrow());
    }

    @Test
    void given_aRay_when_set_then_isAppliedWhenTheSnapshotIsAcquired()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(null, 0);

        gizmo.setVisible(false);

        // Action
        gizmo.setRay(new Ray(new Vector3Dd(1, 2, 3), new Vector3Dd(0, 1, 0)), 0.75);
        Vector3Dd positionBefore = gizmo.getPosition();
        boolean hadSnapshot = gizmo.acquireSnapshot() != null;

        // Assert
        assertThat(gizmo.isVisible()).isTrue();
        assertThat(positionBefore.length()).isCloseTo(0.0, offset(EPS));
        assertThat(hadSnapshot).isTrue();
        assertThat(gizmo.getCurrentSnapshot()).isNotNull();
        assertThat(gizmo.getPosition().distance(new Vector3Dd(1, 2, 3))).isCloseTo(0.0, offset(EPS));
        assertThat(gizmo.getDirection().distance(new Vector3Dd(0, 1, 0))).isCloseTo(0.0, offset(EPS));
        assertThat(gizmo.getRotationAngleInRadians()).isCloseTo(0.75, offset(EPS));
        // x, y, z, yaw and pitch
        assertThat(gizmo.getInputGizmo().getValue(2)).isCloseTo(3.0, offset(EPS));
        assertThat(gizmo.getInputGizmo().getValue(3)).isCloseTo(90.0, offset(EPS));
        assertThat(gizmo.getInputGizmo().getValue(4)).isCloseTo(0.0, offset(EPS));
        // The snapshot is given once
        assertThat(gizmo.acquireSnapshot()).isNull();
    }

    @Test
    void given_severalDirections_when_applied_then_theArrowPointsToThem()
    {
        // 1. Arrange
        Vector3Dd[] directions = {
            new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, -1), new Vector3Dd(1, 0, 0),
            new Vector3Dd(0.6, 0, 0.8), new Vector3Dd(-0.48, 0.6, -0.64)
        };

        for ( int i = 0; i < 5; i++ ) {
            RayGizmo gizmo = new RayGizmo(null, 0);

            // Action
            gizmo.setRay(new Ray(new Vector3Dd(0, 0, 0), directions[i]), 0.0);
            gizmo.acquireSnapshot();
            Vector3Dd arrow = gizmo.getBody().getRotation().multiply(new Vector3Dd(0, 0, 1));
            Vector3Dd back = gizmo.getBody().getRotationInverse().multiply(directions[i]);

            // Assert
            assertThat(arrow.distance(directions[i])).as("" + i).isCloseTo(0.0, offset(1.0e-6));
            assertThat(back.distance(new Vector3Dd(0, 0, 1))).as("" + i).isCloseTo(0.0, offset(1.0e-6));
        }
    }

    @Test
    void given_aMaximumOfReflections_when_aRayBounces_then_itStopsThereOrWhenItMisses()
    {
        // 1. Arrange
        // (the third ray leaves the corridor)
        RayGizmo gizmo = new RayGizmo(RayGizmoTest::hitCorridor, 0);

        // Action
        int withoutReflections = countRays(gizmo);
        gizmo.setMaxNumOfReflections(1);
        int withOne = countRays(gizmo);
        gizmo.setMaxNumOfReflections(10);
        int withMany = countRays(gizmo);
        gizmo.setMaxNumOfReflections(-5);

        // Assert
        assertThat(withoutReflections).isEqualTo(1);
        assertThat(withOne).isEqualTo(2);
        assertThat(withMany).isEqualTo(3);
        assertThat(gizmo.getMaxNumOfReflections()).isEqualTo(0);
    }

    @Test
    void given_aHitWithoutNormal_when_reflecting_then_thereIsNoReflectedRay()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(RayGizmoTest::hitWithoutNormal, 5);

        // Action
        int rays = countRays(gizmo);

        // Assert
        assertThat(rays).isEqualTo(1);
    }

    @Test
    void given_aBouncingRay_when_reflected_then_theAngleIsKept()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(RayGizmoTest::hitCorridor, 1);
        double half = Math.sqrt(0.5);

        // Action
        countRays(gizmo);
        Ray reflected = gizmo.getCurrentSnapshot().rays().get(1);

        // Assert
        // (it hits the floor at (1, 0, 0))
        assertThat(reflected.getOrigin().distance(new Vector3Dd(1, 0, 0))).isCloseTo(0.0, offset(1.0e-3));
        assertThat(reflected.getDirection().normalized().distance(new Vector3Dd(half, 0, half))).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_noSnapshot_when_buildingTheScene_then_onlyTheCurrentRayIsShown()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(null, 0);

        // Action
        SimpleScene scene = gizmo.buildScene();

        // Assert
        assertThat(scene.getSimpleBodies().size()).isEqualTo(1);
        assertThat(scene.getSimpleBodies().get(0).getPosition().length()).isCloseTo(0.0, offset(EPS));
        assertThat(colorDistance(scene.getSimpleBodies().get(0), RayGizmo.DEFAULT_RAY_COLOR)).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_aRayThatMisses_when_buildingTheScene_then_threeDotsContinueIt()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(null, 0);

        gizmo.setSourceRayColor(new ColorRgb(0, 1, 0));
        gizmo.setRay(new Ray(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, 1)), 0.0);
        gizmo.acquireSnapshot();

        // Action
        SimpleScene scene = gizmo.buildScene();

        // Assert
        // (without a camera the ray has a length of 8, twice the one of the
        // normals, and the dots are at each quarter of it)
        assertThat(gizmo.getSourceRayColor().g()).isCloseTo(1.0, offset(EPS));
        assertThat(scene.getSimpleBodies().size()).isEqualTo(4);
        for ( int i = 1; i <= 3; i++ ) {
            Vector3Dd dot = scene.getSimpleBodies().get(i).getPosition();
            assertThat(dot.distance(new Vector3Dd(0, 0, 1 + 8 + 2 * i))).as("" + i).isCloseTo(0.0, offset(EPS));
            assertThat(colorDistance(scene.getSimpleBodies().get(i), new ColorRgb(0, 1, 0))).as("" + i).isCloseTo(0.0, offset(EPS));
        }
    }

    @Test
    void given_aBouncingRay_when_buildingTheScene_then_eachHitHasItsNormalAndTheLastRayItsDots()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(RayGizmoTest::hitCorridor, 10);
        ColorRgb red = new ColorRgb(1, 0, 0);
        ColorRgb green = new ColorRgb(0, 1, 0);
        ColorRgb blue = new ColorRgb(0, 0, 1);
        ColorRgb white = new ColorRgb(1, 1, 1);
        ArrayList<ColorRgb> normalColors = new ArrayList<>();
        ArrayList<ColorRgb> reflectedColors = new ArrayList<>();

        normalColors.add(red);
        normalColors.add(green);
        reflectedColors.add(blue);
        reflectedColors.add(white);
        gizmo.setNormalRayColors(normalColors);
        gizmo.setReflectedRayColors(reflectedColors);
        countRays(gizmo);

        // Action
        SimpleScene scene = gizmo.buildScene();
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();

        // Assert
        // Source ray and normal, first reflection and normal, second
        // reflection and its three dots
        assertThat(bodies.size()).isEqualTo(8);
        assertThat(colorDistance(bodies.get(0), RayGizmo.DEFAULT_RAY_COLOR)).isCloseTo(0.0, offset(EPS));
        assertThat(colorDistance(bodies.get(1), red)).isCloseTo(0.0, offset(EPS));
        assertThat(bodies.get(1).getPosition().distance(new Vector3Dd(1, 0, 0))).isCloseTo(0.0, offset(1.0e-6));
        assertThat(colorDistance(bodies.get(2), blue)).isCloseTo(0.0, offset(EPS));
        assertThat(colorDistance(bodies.get(3), green)).isCloseTo(0.0, offset(EPS));
        assertThat(bodies.get(3).getPosition().distance(new Vector3Dd(3, 0, 2))).isCloseTo(0.0, offset(1.0e-3));
        for ( int i = 4; i < 8; i++ ) {
            assertThat(colorDistance(bodies.get(i), white)).as("" + i).isCloseTo(0.0, offset(EPS));
        }
    }

    @Test
    void given_rayColors_when_set_then_theyAreKept()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(null, 0);
        ArrayList<ColorRgb> colors = new ArrayList<>();

        colors.add(new ColorRgb(0.25, 0.5, 0.75));
        double defaultDistance = gizmo.getNormalRayColors().get(0).distance(RayGizmo.DEFAULT_NORMAL_COLOR);

        // Action
        gizmo.setNormalRayColors(colors);
        gizmo.setReflectedRayColors(colors);
        gizmo.setRefractedRayColors(colors);

        // Assert
        assertThat(defaultDistance).isCloseTo(0.0, offset(EPS));
        assertThat(gizmo.getNormalRayColors().get(0).distance(colors.get(0))).isCloseTo(0.0, offset(EPS));
        assertThat(gizmo.getReflectedRayColors().get(0).distance(colors.get(0))).isCloseTo(0.0, offset(EPS));
        assertThat(gizmo.getRefractedRayColors().get(0).distance(colors.get(0))).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_recentData_when_updated_then_theGizmoIsStillVisible()
    {
        // 1. Arrange
        RayGizmo gizmo = new RayGizmo(null, 0);

        gizmo.setDisableAfterElapsedSeconds(3600.0);
        gizmo.setRay(new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0)), 0.0);

        // Action
        gizmo.update();

        // Assert
        assertThat(gizmo.isVisible()).isTrue();
        assertThat(gizmo.getDisableAfterElapsedSeconds()).isCloseTo(3600.0, offset(0.0));
        assertThat(gizmo.getPreviousDataTime()).isEqualTo(gizmo.getLastDataTime());
    }

    @Test
    void given_anOrthogonalCamera_when_measuringTheNormals_then_theyAreAFifthOfTheVisibleHeight()
    {
        // 1. Arrange
        Camera camera = new Camera();

        camera.updateViewportResize(400, 400);
        camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        camera.setOrthogonalZoom(0.25);

        // Action
        double length = RayGizmo.calculateVisibleNormalLength(camera, new Vector3Dd(3, 4, 5));

        // Assert
        // (the visible height is 2 / zoom)
        assertThat(length).isCloseTo(8.0 * 0.2, offset(EPS));
    }

    @Test
    void given_theRollIndicator_when_built_then_isAFinWithAUnitNormalAcrossItsPlane()
    {
        // Action
        RayGizmo.RollIndicatorMesh mesh = RayGizmo.buildRollIndicatorMesh();
        float[] p = mesh.positions();
        float[] n = mesh.normals();
        Vector3Dd tip = new Vector3Dd(p[0], p[1], p[2]);
        Vector3Dd left = new Vector3Dd(p[3], p[4], p[5]);
        Vector3Dd right = new Vector3Dd(p[6], p[7], p[8]);

        // Assert
        // The tip is over the X axis, farther and higher than the symmetric base
        assertThat(tip.y()).isCloseTo(0.0, offset(EPS));
        assertThat(tip.x()).isGreaterThan(left.x());
        assertThat(tip.z()).isGreaterThan(left.z());
        assertThat(left.y()).isCloseTo(-right.y(), offset(EPS));
        for ( int i = 0; i < 3; i++ ) {
            Vector3Dd normal = new Vector3Dd(n[3 * i], n[3 * i + 1], n[3 * i + 2]);
            assertThat(normal.length()).isCloseTo(1.0, offset(1.0e-6));
            assertThat(normal.dotProduct(left.subtract(tip))).isCloseTo(0.0, offset(1.0e-6));
            assertThat(normal.dotProduct(right.subtract(tip))).isCloseTo(0.0, offset(1.0e-6));
        }
    }

    @Test
    void given_differentNumbersOfRaysAndIntersections_when_creatingASnapshot_then_isRejected()
    {
        // 1. Arrange
        ArrayList<Ray> rays = new ArrayList<>();
        ArrayList<Intersection> intersections = new ArrayList<>();

        rays.add(new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1)));

        // Action / Assert
        assertThatThrownBy(() -> new RayGizmo.RaySnapshot(0.0, rays, intersections))
            .isInstanceOf(IllegalArgumentException.class);
    }
}
