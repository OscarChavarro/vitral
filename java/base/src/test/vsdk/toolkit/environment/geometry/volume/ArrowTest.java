package vsdk.toolkit.environment.geometry.volume;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/** An arrow along +Z: a cylinder from z = 0 and a cone on top of it. */
class ArrowTest
{
    private static final double EPSILON = 1e-9;

    private static void assertNear(Vector3Dd actual, Vector3Dd expected)
    {
        assertThat(actual.subtract(expected).length())
            .as("%s instead of %s", actual, expected).isLessThan(EPSILON);
    }

    @ParameterizedTest
    @CsvSource({
        // Side of the cylinder, side of the head, ring under the head and base
        "5,0,1, -1,0,0,  0.5,0,1,    1,0,0",
        "5,0,3, -1,0,0,  0.5,0,3,    2,0,1",
        "0.75,0,-5, 0,0,1,  0.75,0,2,  0,0,-1",
        "0.25,0,-5, 0,0,1,  0.25,0,0,  0,0,-1",
        "0.25,0,9, 0,0,-1,  0.25,0,3.5,  2,0,1"
    })
    void given_aRayToEachPart_when_intersected_then_hitsThatPart(double ox, double oy, double oz,
        double dx, double dy, double dz, double px, double py, double pz,
        double nx, double ny, double nz)
    {
        // 1. Arrange
        Arrow arrow = new Arrow(2, 2, 0.5, 1);
        Ray ray = new Ray(new Vector3Dd(ox, oy, oz), new Vector3Dd(dx, dy, dz));
        Vector3Dd point = new Vector3Dd(px, py, pz);
        double t = point.subtract(ray.getOrigin()).length();
        RayHit hit = new RayHit();
        RayHit distanceHit = new RayHit(RayHit.DETAIL_NONE, false);
        RayHit rayHit = new RayHit(RayHit.DETAIL_NONE, true);
        RayHit detail = new RayHit();

        // Action
        boolean hasHit = arrow.doIntersectionFirstHit(ray, hit);
        boolean hasDistance = arrow.doIntersectionFirstHit(ray, distanceHit);
        boolean hasRay = arrow.doIntersectionFirstHit(ray, rayHit);
        Ray hitRay = arrow.doIntersectionFirstHit(ray);
        arrow.doExtraInformation(ray, t, detail);

        // Assert
        assertThat(hasHit && hasDistance && hasRay).isTrue();
        assertThat(arrow.doIntersectionFirstHit(ray, null)).isTrue();
        assertNear(hit.getPoint(), point);
        assertNear(hit.getNormal(), new Vector3Dd(nx, ny, nz).normalized());
        assertNear(detail.getPoint(), point);
        assertThat(hit.getRay().getT()).isCloseTo(t, within(EPSILON));
        assertThat(distanceHit.getHitDistance()).isCloseTo(t, within(EPSILON));
        assertThat(rayHit.getRay().getT()).isCloseTo(t, within(EPSILON));
        assertThat(hitRay.getT()).isCloseTo(t, within(EPSILON));
    }

    @Test
    void given_aRayBesideTheCylinder_when_intersected_then_itMisses()
    {
        // 1. Arrange
        Arrow arrow = new Arrow(2, 2, 0.5, 1);
        Ray ray = new Ray(new Vector3Dd(0.75, 5, 1), new Vector3Dd(0, -1, 0));

        // Action / Assert
        assertThat(arrow.doIntersectionFirstHit(ray)).isNull();
        assertThat(arrow.doIntersectionFirstHit(ray, new RayHit())).isFalse();
        assertThat(arrow.doIntersectionFirstHit(ray, null)).isFalse();
    }

    @Test
    void given_newSizes_when_set_then_theIntersectionsUseThem()
    {
        // 1. Arrange
        Arrow arrow = new Arrow(1, 1, 1, 1);

        // Action
        arrow.setBaseLength(2);
        arrow.setHeadLength(4);
        arrow.setBaseRadius(0.5);
        arrow.setHeadRadius(2);

        // Assert
        assertThat(arrow.getBaseLength()).isEqualTo(2);
        assertThat(arrow.getHeadLength()).isEqualTo(4);
        assertThat(arrow.getBaseRadius()).isEqualTo(0.5);
        assertThat(arrow.getHeadRadius()).isEqualTo(2);
        assertThat(arrow.getMinMax()).containsExactly(-2, -2, 0, 2, 2, 6);
        assertThat(arrow.doIntersectionFirstHit(
            new Ray(new Vector3Dd(5, 0, 1), new Vector3Dd(-1, 0, 0))).getT())
            .isCloseTo(4.5, within(EPSILON));
        assertThat(arrow.doIntersectionFirstHit(
            new Ray(new Vector3Dd(5, 0, 4), new Vector3Dd(-1, 0, 0))).getT())
            .isCloseTo(4, within(EPSILON));
    }

    @ParameterizedTest
    @CsvSource({ "0.5,1,1", "0.5,1,3", "1,0.5,1", "1,0.5,4", "1,1,1", "1,1,3" })
    void given_anyDivisions_when_exported_then_theBrepIsValidAndHasTheVolumeOfTheArrow(
        double baseRadius, double headRadius, int heightDivisions)
    {
        // 1. Arrange
        Arrow arrow = new Arrow(2, 3, baseRadius, headRadius);
        double volume = Math.PI*(2*baseRadius*baseRadius + headRadius*headRadius);

        // Action
        var solid = arrow.exportToPolyhedralBoundedSolid(60, heightDivisions);

        // Assert
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(solid)).isTrue();
        assertThat(BrepMeasures.volume(solid)).isBetween(0.99*volume, volume);
        assertThat(BrepMeasures.minMax(solid)).containsExactly(
            arrow.getMinMax(), within(1e-9));
    }

    @Test
    void given_noDivisions_when_exported_then_theMinimumOnesAreUsed()
    {
        // 1. Arrange
        Arrow arrow = new Arrow(2, 3, 0.5, 1);

        // Action
        var byDefault = arrow.exportToPolyhedralBoundedSolid();
        var minimum = arrow.exportToPolyhedralBoundedSolid(0, 0);

        // Assert
        assertThat(byDefault.getPolygonsList().size()).isGreaterThan(minimum.getPolygonsList().size());
        assertThat(minimum.getPolygonsList().size()).isEqualTo(10);
    }

    @ParameterizedTest
    @CsvSource({
        "5, 0, 1, -1, 0, 0, 4.5, 0.5, 0, 1, 1, 0, 0",
        "5, 0, 1, -1, 0, 0, 5.5, -0.5, 0, 1, -1, 0, 0",
        "5, 0, 3, -1, 0, 0, 4.5, 0.5, 0, 3, 2, 0, 1",
        "5, 0, 3, -1, 0, 0, 5.5, -0.5, 0, 3, -2, 0, 1",
        "0.25, 0, 9, 0, 0, -1, 5.5, 0.25, 0, 3.5, 2, 0, 1",
        "0.25, 0, 9, 0, 0, -1, 9, 0.25, 0, 0, 0, 0, -1",
        "0.75, 0, 9, 0, 0, -1, 7, 0.75, 0, 2, 0, 0, -1" })
    void given_anyCrossingOfARay_when_theExtraInformationIsAsked_then_itIsThatOfItsDistance(
        double ox, double oy, double oz, double dx, double dy, double dz, double t,
        double px, double py, double pz, double nx, double ny, double nz)
    {
        // 1. Arrange
        Arrow arrow = new Arrow(2, 2, 0.5, 1);
        Ray ray = new Ray(new Vector3Dd(ox, oy, oz), new Vector3Dd(dx, dy, dz));
        RayHit detail = new RayHit();

        // Action
        arrow.doExtraInformation(ray, t, detail);

        // Assert
        assertNear(detail.getPoint(), new Vector3Dd(px, py, pz));
        assertNear(detail.getNormal(), new Vector3Dd(nx, ny, nz).normalized());
        assertThat(detail.getRay().getT()).isCloseTo(t, within(EPSILON));
    }

    @Test
    void given_aRayFromInside_when_itReachesBothPartsAtOnce_then_thereIsAHit()
    {
        // 1. Arrange
        Arrow arrow = new Arrow(2, 2, 0.5, 1);
        Ray ray = new Ray(new Vector3Dd(0.25, 0, 1), new Vector3Dd(0, 0, 1));
        RayHit hit = new RayHit();

        // Action
        Ray hitRay = arrow.doIntersectionFirstHit(ray);
        boolean found = arrow.doIntersectionFirstHit(ray, hit);

        // Assert
        assertThat(found).isTrue();
        assertThat(hitRay).isNotNull();
        assertThat(hitRay.getT()).isCloseTo(1, within(EPSILON));
        assertThat(hit.getRay().getT()).isCloseTo(1, within(EPSILON));
    }
}
