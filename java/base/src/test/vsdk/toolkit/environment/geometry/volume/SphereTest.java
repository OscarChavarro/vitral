package vsdk.toolkit.environment.geometry.volume;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingTestCollector;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/SphereTest.cpp`;
each test method has the name of its cpp test.
*/
class SphereTest
{
    @Test
    void FirstHitCrossingsAndDetailUseSameParameter()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        Ray ray = Ray.fromAffine(new Vector3Dd(-3,0,0), new Vector3Dd(2,0,0));
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL);
        RayCrossingTestCollector crossings = new RayCrossingTestCollector();

        // Action
        final boolean hitFound = sphere.doIntersectionFirstHit(ray, hit);
        sphere.emitRayCrossings(ray, new RayCrossingQuery(0,10), crossings);
        Ray pointerHit= sphere.doIntersectionFirstHit(ray);

        // Assert
        expectTrue(hitFound);
        expectDoubleEq(1, hit.getHitDistance());
        expectDoubleEq(-1, hit.getPoint().x());
        expectDoubleEq(-1, hit.getNormal().x());
        expectNe(null, hit.getRay());
        expectDoubleEq(2, hit.getRay().getDirection().x());
        expectEq(2L, crossings.roots.size());
        expectDoubleEq(crossings.roots.get(0), hit.getHitDistance());
        expectNe(null, pointerHit);
        expectDoubleEq(hit.getHitDistance(), pointerHit.getT());
        expectDoubleEq(2, pointerHit.getDirection().x());
    }

    @Test
    void InteriorExitAndClippedFarRoot()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        Ray ray = Ray.fromAffine(new Vector3Dd(), new Vector3Dd(2,0,0));
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL);

        // Action
        final boolean firstHitFound = sphere.doIntersectionFirstHit(ray, hit);

        // Assert
        expectTrue(firstHitFound);
        expectDoubleEq(0.5, hit.getHitDistance());
        expectDoubleEq(1, hit.getPoint().x());
        expectDoubleEq(1, hit.getNormal().x());

        // Action
        ray = ray.withOrigin(new Vector3Dd(-3,0,0));
        final boolean secondHitFound =
            sphere.doIntersectionFirstHit(ray, new RayCrossingQuery(1.25,2), hit);

        // Assert
        expectTrue(secondHitFound);
        expectDoubleEq(2, hit.getHitDistance());
        expectDoubleEq(1, hit.getPoint().x());

        // Action
        final boolean thirdHitFound =
            sphere.doIntersectionFirstHit(ray, new RayCrossingQuery(1.25,1.75), hit);
        final boolean fourthHitFound =
            sphere.doIntersectionFirstHit(ray, new RayCrossingQuery(2,2), null);
        final boolean fifthHitFound =
            sphere.doIntersectionFirstHit(ray, new RayCrossingQuery(3,2), hit);

        // Assert
        expectFalse(thirdHitFound);
        expectTrue(fourthHitFound);
        expectFalse(fifthHitFound);
    }

    @Test
    void TangencyAndDistanceOnly()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        Ray ray = Ray.fromAffine(new Vector3Dd(-2,1,0), new Vector3Dd(1,0,0));
        RayHit hit = new RayHit(RayHit.DETAIL_NONE, false);

        // Action
        final boolean firstHitFound = sphere.doIntersectionFirstHit(ray, hit);

        // Assert
        expectTrue(firstHitFound);
        expectDoubleEq(2, hit.getHitDistance());
        expectEq(null, hit.getRay());

        // Action
        ray = ray.withDirection(new Vector3Dd());
        final boolean secondHitFound = sphere.doIntersectionFirstHit(ray, hit);
        Sphere oblique = new Sphere(Math.sqrt(5.0));
        ray = Ray.fromAffine(new Vector3Dd(-6,-3,0), new Vector3Dd(2,1,0));
        final boolean thirdHitFound = oblique.doIntersectionFirstHit(ray, hit);

        // Assert
        expectFalse(secondHitFound);
        expectTrue(thirdHitFound);
        expectNear(2, hit.getHitDistance(), 1e-12);
    }

    @Test
    void SceneFastPathAndDetailAgreeForAffineRay()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        SimpleBody body = new SimpleBody();
        body.setGeometryReference(sphere);
        body.setPosition(new Vector3Dd(10,0,0));
        Ray ray = Ray.fromAffine(new Vector3Dd(7,0,0), new Vector3Dd(2,0,0));
        RayHit distance = new RayHit(RayHit.DETAIL_NONE, false);
        RayHit detail = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL);

        // Action
        final boolean firstHitFound = body.doIntersectionFirstHit(ray, distance);
        final boolean secondHitFound = body.doIntersectionFirstHit(ray, detail);

        // Assert
        expectTrue(firstHitFound);
        expectTrue(secondHitFound);
        expectDoubleEq(1, distance.getHitDistance());
        expectDoubleEq(distance.getHitDistance(), detail.getHitDistance());
        expectDoubleEq(9, detail.getPoint().x());
        expectDoubleEq(-1, detail.getNormal().x());
        expectNe(null, detail.getRay());
        expectDoubleEq(2, detail.getRay().getDirection().x());

        // Action
        ray = ray.withOrigin(new Vector3Dd(10,0,0));
        final boolean thirdHitFound = body.doIntersectionFirstHit(ray, distance);
        final boolean fourthHitFound = body.doIntersectionFirstHit(ray, detail);

        // Assert
        expectTrue(thirdHitFound);
        expectTrue(fourthHitFound);
        expectDoubleEq(0.5, distance.getHitDistance());
        expectDoubleEq(distance.getHitDistance(), detail.getHitDistance());
        expectDoubleEq(11, detail.getPoint().x());
    }

    @Test
    void NegativeNonuniformScalePreservesWorldParameter()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        SimpleBody body = new SimpleBody();
        body.setGeometryReference(sphere);
        body.setPosition(new Vector3Dd(10,0,0));
        body.setScale(new Vector3Dd(-2,3,1));
        Ray ray = Ray.fromAffine(new Vector3Dd(4,0,0), new Vector3Dd(2,0,0));
        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL);

        // Action
        final boolean firstHitFound = body.doIntersectionFirstHit(ray, hit);

        // Assert
        expectTrue(firstHitFound);
        expectDoubleEq(2, hit.getHitDistance());
        expectDoubleEq(8, hit.getPoint().x());
        expectDoubleEq(-1, hit.getNormal().x());
        expectNe(null, hit.getRay());
        expectDoubleEq(2, hit.getRay().getDirection().x());

        // Action
        ray = ray.withOrigin(new Vector3Dd(10,0,0));
        final boolean secondHitFound = body.doIntersectionFirstHit(ray, hit);

        // Assert
        expectTrue(secondHitFound);
        expectDoubleEq(1, hit.getHitDistance());
        expectDoubleEq(12, hit.getPoint().x());
        expectDoubleEq(1, hit.getNormal().x());
    }

    @Test
    void InwardShadowBiasFindsTheAnalyticExit()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        SimpleBody body = new SimpleBody();
        body.setGeometryReference(sphere);
        final Vector3Dd surfacePoint = new Vector3Dd(1,0,0);
        final Vector3Dd lightDirection = new Vector3Dd(-0.1,1,0).normalized();
        final double bias = 1e-6;
        Ray shadowRay = Ray.fromAffine(surfacePoint.add(lightDirection.multiply(bias)),
            lightDirection);
        RayHit hit = new RayHit(RayHit.DETAIL_NONE, false);
        // On the unit sphere, the other chord endpoint lies at -2*(p dot d).
        final double expectedExit = -2 * surfacePoint.dotProduct(lightDirection) - bias;

        // Action
        final int containment = sphere.doContainmentTest(shadowRay.getOrigin(), 0);
        final boolean hitFound = body.doIntersectionFirstHit(shadowRay, hit);

        // Assert
        expectEq(Geometry.INSIDE, containment);
        expectTrue(hitFound);
        expectNear(expectedExit, hit.getHitDistance(), 1e-12);
        expectGt(hit.getHitDistance(), bias);
    }

    @Test
    void RequestedAndAvailableAreDistinctAndResettable()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        Ray ray = Ray.fromAffine(new Vector3Dd(0,0,2), new Vector3Dd(0,0,-1));

        // Action
        RayHit hit = new RayHit(RayHit.DETAIL_ALL);

        // Assert
        expectFalse(hit.isDetailAvailabilityKnown());

        // Action
        final boolean hitFound = sphere.doIntersectionFirstHit(ray, hit);

        // Assert
        RayHit copied = new RayHit(hit);
        expectTrue(hitFound);
        expectTrue(hit.isDetailAvailabilityKnown());
        expectEq(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, hit.getAvailableDetailMask());
        expectEq((int)(RayHit.DETAIL_ALL), hit.getRequiredDetailMask());
        expectTrue(copied.isDetailAvailabilityKnown());
        expectEq(hit.getAvailableDetailMask(), copied.getAvailableDetailMask());

        // Action
        hit.resetForDistanceOnly();

        // Assert
        expectFalse(hit.isDetailAvailabilityKnown());
        expectEq((int)(RayHit.DETAIL_NONE), hit.getAvailableDetailMask());
        expectTrue(copied.isDetailAvailabilityKnown());
    }

    /**
    The hit of a ray from outside along -direction with the unit sphere, asking for its UV
    */
    private static RayHit sphereHitToward(Vector3Dd direction)
    {
        Sphere sphere = new Sphere(1.0);
        RayHit hit = new RayHit(RayHit.DETAIL_UV, false);
        expectTrue(sphere.doIntersectionFirstHit(Ray.fromAffine(direction.multiply(5.0), direction.multiply(-1.0)), hit));
        return hit;
    }

    /**
    u (taken modulo 1) and v of that hit
    */
    private static void sphereUvToward(Vector3Dd direction, double[] u, double[] v)
    {
        RayHit hit = sphereHitToward(direction);
        expectNe(0, hit.getAvailableDetailMask() & RayHit.DETAIL_UV);
        u[0] = hit.getU() - Math.floor(hit.getU());
        v[0] = hit.getV();
    }

    /**
    u grows counterclockwise about +Z from the +X meridian, also on the meridian x = 0 and near it
    */
    @Test
    void TextureLongitudeIsContinuousAcrossTheYMeridian()
    {
        double[][] expected = {
            { 1, 0, 0, 0.0 }, { 0, 1, 0, 0.25 }, { -1, 0, 0, 0.5 }, { 0, -1, 0, 0.75 }
        };
        for ( int i = 0; i < 4; i++ ) {
            double[] u = {0.0};
            double[] v = {0.0};
            sphereUvToward(new Vector3Dd(expected[i][0], expected[i][1], expected[i][2]), u, v);
            expectNear(expected[i][3], u[0], 1e-12, "axis " + i);
            expectNear(0.5, v[0], 1e-12, "axis " + i);
        }
        // Inside the old [0, EPSILON] strip of x, on both sides of +Y and -Y
        double[] xs = { 1e-14, 0.0, -1e-14 };
        for ( int i = 0; i < 3; i++ ) {
            double[] u = {0.0};
            double[] v = {0.0};
            sphereUvToward(new Vector3Dd(xs[i], 1, 0).normalized(), u, v);
            expectNear(0.25, u[0], 1e-9, "x " + xs[i]);
            sphereUvToward(new Vector3Dd(xs[i], -1, 0).normalized(), u, v);
            expectNear(0.75, u[0], 1e-9, "x " + xs[i]);
        }
    }

    /**
    The poles have no longitude: their UV is not available
    */
    @Test
    void PolesHaveNoTextureCoordinates()
    {
        expectEq(0, sphereHitToward(new Vector3Dd(0, 0, 1)).getAvailableDetailMask() & RayHit.DETAIL_UV);
        expectEq(0, sphereHitToward(new Vector3Dd(0, 0, -1)).getAvailableDetailMask() & RayHit.DETAIL_UV);
    }
}
