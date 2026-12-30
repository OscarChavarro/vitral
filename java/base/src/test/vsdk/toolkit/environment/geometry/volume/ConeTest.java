package vsdk.toolkit.environment.geometry.volume;

import java.util.Random;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Intersection of rays with cylinders, cones and truncated cones, and their
boundary representations.
*/
class ConeTest
{
    private static final double EPSILON = 1e-9;

    private static void assertNear(Vector3Dd actual, Vector3Dd expected)
    {
        assertThat(actual.subtract(expected).length())
            .as("%s instead of %s", actual, expected).isLessThan(EPSILON);
    }

    private static RayHit hit(Cone cone, Vector3Dd origin, Vector3Dd direction)
    {
        RayHit hit = new RayHit();
        return cone.doIntersectionFirstHit(new Ray(origin, direction), hit) ? hit : null;
    }

    @ParameterizedTest
    @CsvSource({ "2,1", "1,2", "2,0", "0,2", "1.5,1.5" })
    void given_bothRadii_when_hitFromTheSide_then_thePointAndTheNormalAreOnTheSide(
        double bottomRadius, double topRadius)
    {
        // 1. Arrange
        // At half height the radius is the mean of both
        Cone cone = new Cone(bottomRadius, topRadius, 2);
        double radius = (bottomRadius + topRadius) / 2;
        Vector3Dd normal = new Vector3Dd(2, 0, bottomRadius - topRadius).normalized();

        // Action
        RayHit hit = hit(cone, new Vector3Dd(5, 0, 1), new Vector3Dd(-1, 0, 0));

        // Assert
        assertThat(hit).isNotNull();
        assertThat(hit.getRay().getT()).isCloseTo(5 - radius, within(EPSILON));
        assertNear(hit.getPoint(), new Vector3Dd(radius, 0, 1));
        assertNear(hit.getNormal(), normal);
    }

    @ParameterizedTest
    @CsvSource({ "2,1", "1,2", "1.5,1.5" })
    void given_twoCaps_when_hitAlongTheAxis_then_theirNormalsPointOutwards(
        double bottomRadius, double topRadius)
    {
        // 1. Arrange
        Cone cone = new Cone(bottomRadius, topRadius, 2);

        // Action
        RayHit fromBelow = hit(cone, new Vector3Dd(0.5, 0, -3), new Vector3Dd(0, 0, 1));
        RayHit fromAbove = hit(cone, new Vector3Dd(0.5, 0, 6), new Vector3Dd(0, 0, -1));

        // Assert
        assertThat(fromBelow.getRay().getT()).isCloseTo(3, within(EPSILON));
        assertNear(fromBelow.getNormal(), new Vector3Dd(0, 0, -1));
        assertThat(fromAbove.getRay().getT()).isCloseTo(4, within(EPSILON));
        assertNear(fromAbove.getNormal(), new Vector3Dd(0, 0, 1));
    }

    @ParameterizedTest
    @CsvSource({ "2,1", "1,2", "2,0", "0,2", "1.5,1.5" })
    void given_aRayStartingInside_when_intersected_then_hitsWhereItGoesOut(
        double bottomRadius, double topRadius)
    {
        // 1. Arrange
        Cone cone = new Cone(bottomRadius, topRadius, 2);
        double radius = (bottomRadius + topRadius) / 2;

        // Action
        RayHit hit = hit(cone, new Vector3Dd(0, 0, 1), new Vector3Dd(0, 1, 0));

        // Assert
        assertThat(hit).isNotNull();
        assertNear(hit.getPoint(), new Vector3Dd(0, radius, 1));
        assertThat(hit.getNormal().y()).isPositive();
    }

    @Test
    void given_aRayParallelToALineOfTheSide_when_intersected_then_hitsTheOppositeSide()
    {
        // 1. Arrange
        // The direction of the line from (1, 0, 0) to the apex (0, 0, 1)
        Cone cone = new Cone(1, 0, 1);
        Vector3Dd direction = new Vector3Dd(-1, 0, 1).normalized();

        // Action
        RayHit hit = hit(cone, new Vector3Dd(0, 0, 0.5), direction);

        // Assert
        assertThat(hit).isNotNull();
        assertNear(hit.getPoint(), new Vector3Dd(-0.25, 0, 0.75));
    }

    @Test
    void given_raysWhichPassBeside_when_intersected_then_noneHits()
    {
        // 1. Arrange
        Cone cone = new Cone(1, 0.5, 2);

        // Action / Assert
        assertThat(hit(cone, new Vector3Dd(5, 0, 2.1), new Vector3Dd(-1, 0, 0))).isNull();
        assertThat(hit(cone, new Vector3Dd(5, 0, -0.1), new Vector3Dd(-1, 0, 0))).isNull();
        assertThat(hit(cone, new Vector3Dd(0.9, 5, 1), new Vector3Dd(0, -1, 0))).isNull();
        assertThat(hit(cone, new Vector3Dd(5, 0, 1), new Vector3Dd(1, 0, 0))).isNull();
        assertThat(hit(cone, new Vector3Dd(1.5, 0, 5), new Vector3Dd(0, 0, -1))).isNull();
        assertThat(cone.doIntersectionFirstHit(
            new Ray(new Vector3Dd(5, 0, 1), new Vector3Dd(1, 0, 0)))).isNull();
    }

    @ParameterizedTest
    @CsvSource({ "1,1,0", "1,1,-2", "-1,1,1", "1,-1,1", "NaN,1,1" })
    void given_invalidSizes_when_intersected_then_thereIsNoHit(double bottomRadius,
        double topRadius, double height)
    {
        // 1. Arrange
        Cone cone = new Cone(bottomRadius, topRadius, height);

        // Action
        RayHit hit = hit(cone, new Vector3Dd(5, 0, 0.1), new Vector3Dd(-1, 0, 0));

        // Assert
        assertThat(hit).isNull();
    }

    @ParameterizedTest
    @CsvSource({ "2,1", "1,2", "2,0", "0,2", "1.5,1.5" })
    void given_randomRays_when_intersected_then_theHitsAgreeWithTheContainment(
        double bottomRadius, double topRadius)
    {
        // 1. Arrange
        Cone cone = new Cone(bottomRadius, topRadius, 2);
        Random random = new Random(7);
        int hits = 0;

        for ( int i = 0; i < 2000; i++ ) {
            Vector3Dd origin = new Vector3Dd(8*random.nextDouble() - 4,
                8*random.nextDouble() - 4, 8*random.nextDouble() - 3);
            Vector3Dd target = new Vector3Dd(4*random.nextDouble() - 2,
                4*random.nextDouble() - 2, 2*random.nextDouble());
            Ray ray = new Ray(origin, target.subtract(origin));
            boolean inside = cone.doContainmentTest(origin, EPSILON) == Geometry.INSIDE;
            RayHit distanceHit = new RayHit(RayHit.DETAIL_NONE, false);

            // Action
            RayHit hit = hit(cone, ray.getOrigin(), ray.getDirection());
            boolean hasDistance = cone.doIntersectionFirstHit(ray, distanceHit);

            // Assert
            assertThat(hasDistance).isEqualTo(hit != null);
            if ( cone.doContainmentTest(target, EPSILON) == Geometry.INSIDE || inside ) {
                assertThat(hit).isNotNull();
            }
            if ( hit == null ) {
                continue;
            }
            hits++;
            double t = hit.getRay().getT();
            assertThat(distanceHit.getHitDistance()).isEqualTo(t);
            assertThat(cone.doContainmentTest(hit.getPoint(), 1e-6)).isEqualTo(Geometry.LIMIT);
            assertThat(hit.getNormal().length()).isCloseTo(1, within(EPSILON));
            assertThat(hit.getNormal().dotProduct(ray.getDirection()) > 0).isEqualTo(inside);
            assertThat(cone.doContainmentTest(
                origin.add(ray.getDirection().multiply(t/2)), EPSILON) == Geometry.INSIDE)
                .isEqualTo(inside);
        }
        assertThat(hits).isGreaterThan(500);
    }

    @ParameterizedTest
    @CsvSource({ "2,1,1", "1,2,3", "2,0,1", "2,0,4", "0,2,1", "0,2,4", "1.5,1.5,2" })
    void given_anyRadii_when_exported_then_theBrepIsValidAndHasTheVolumeOfTheCone(
        double bottomRadius, double topRadius, int heightDivisions)
    {
        // 1. Arrange
        Cone cone = new Cone(bottomRadius, topRadius, 3);
        double volume = Math.PI*3/3*(bottomRadius*bottomRadius +
            bottomRadius*topRadius + topRadius*topRadius);

        // Action
        var solid = cone.exportToPolyhedralBoundedSolid(60, heightDivisions);

        // Assert
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(solid)).isTrue();
        assertThat(BrepMeasures.volume(solid)).isBetween(0.99*volume, volume);
        assertThat(BrepMeasures.minMax(solid)).containsExactly(
            cone.getMinMax(), within(1e-9));
    }

    @ParameterizedTest
    @CsvSource({ "2,1", "2,0", "0,2" })
    void given_anyRadii_when_exportedWithoutCaps_then_theLaminaHasNoVolume(
        double bottomRadius, double topRadius)
    {
        // 1. Arrange
        Cone cone = new Cone(bottomRadius, topRadius, 3);

        // Action
        var solid = cone.exportToPolyhedralBoundedSolid(12, 1, false);

        // Assert
        assertThat(solid.getPolygonsList().size()).isEqualTo(24);
        assertThat(BrepMeasures.volume(solid)).isCloseTo(0, within(1e-9));
        assertThat(BrepMeasures.minMax(solid)).containsExactly(
            cone.getMinMax(), within(1e-9));
    }

    @Test
    void given_aHit_when_theExtraInformationIsAsked_then_itIsTheSameHit()
    {
        // 1. Arrange
        Cone cone = new Cone(1, 1, 1);
        cone.setBottomRadius(2);
        cone.setTopRadius(1);
        cone.setHeight(2);
        Ray ray = new Ray(new Vector3Dd(5, 0, 1), new Vector3Dd(-1, 0, 0));
        Ray hitRay = cone.doIntersectionFirstHit(ray);
        RayHit detail = new RayHit();

        // Action
        cone.doExtraInformation(ray, hitRay.getT(), detail);

        // Assert
        assertThat(cone.getBottomRadius()).isEqualTo(2);
        assertThat(cone.getTopRadius()).isEqualTo(1);
        assertThat(cone.getHeight()).isEqualTo(2);
        assertThat(hitRay.getT()).isCloseTo(3.5, within(EPSILON));
        assertNear(detail.getPoint(), new Vector3Dd(1.5, 0, 1));
    }

    @ParameterizedTest
    @CsvSource({
        "5,0,1, -1,0,0, 3.5, 1.5,0,1, 2,0,1", "5,0,1, -1,0,0, 6.5, -1.5,0,1, -2,0,1",
        "0.5,0,5, 0,0,-1, 3, 0.5,0,2, 0,0,1", "0.5,0,5, 0,0,-1, 5, 0.5,0,0, 0,0,-1" })
    void given_anyCrossingOfARay_when_theExtraInformationIsAsked_then_itIsThatOfItsDistance(
        double ox, double oy, double oz, double dx, double dy, double dz, double t,
        double px, double py, double pz, double nx, double ny, double nz)
    {
        // 1. Arrange
        Cone cone = new Cone(2, 1, 2);
        Ray ray = new Ray(new Vector3Dd(ox, oy, oz), new Vector3Dd(dx, dy, dz));
        RayHit detail = new RayHit();

        // Action
        cone.doExtraInformation(ray, t, detail);

        // Assert
        assertNear(detail.getPoint(), new Vector3Dd(px, py, pz));
        assertNear(detail.getNormal(), new Vector3Dd(nx, ny, nz).normalized());
    }
}
