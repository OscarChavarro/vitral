package vsdk.toolkit.environment.geometry;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.processing.Containment;

import static org.assertj.core.api.Assertions.assertThat;

/**
A geometry which only implements the mandatory methods says explicitly that
the other queries are not supported.
*/
class GeometryTest
{
    private static class MinimalGeometry extends Geometry
    {
        private int queries;

        @Override
        public boolean doIntersectionFirstHit(Ray inRay, RayHit outHit)
        {
            queries++;
            return true;
        }

        @Override
        public double[] getMinMax()
        {
            return new double[] { 0, 0, 0, 1, 1, 1 };
        }
    }

    private MinimalGeometry geometry;
    private Ray ray;

    @BeforeEach
    void createGeometry()
    {
        geometry = new MinimalGeometry();
        ray = new Ray(new Vector3Dd(0, 0, 5), new Vector3Dd(0, 0, -1));
    }

    @Test
    void given_aMinimalGeometry_when_rayQueriesAreDone_then_areUnsupported()
    {
        // 1. Arrange
        RayCrossingQuery query = new RayCrossingQuery(0, 100);

        // Action
        RayFirstHitStatus firstHit = geometry.queryFirstHit(ray, query, new RayHit());
        RayFirstHitStatus detail =
            geometry.querySurfaceDetail(ray, new RayBoundary(), new RayHit());
        RayFirstHitStatus withoutResults = geometry.queryFirstHit(ray, query, null, null);
        RaySolidQueryStatus solid =
            geometry.classifyRay(ray, query, new RaySolidClassification());
        RayCrossingSupport crossings = geometry.emitRayCrossings(ray, query, null);

        // Assert
        assertThat(firstHit).isEqualTo(RayFirstHitStatus.Unsupported);
        assertThat(detail).isEqualTo(RayFirstHitStatus.Unsupported);
        assertThat(withoutResults).isEqualTo(RayFirstHitStatus.Unsupported);
        assertThat(solid).isEqualTo(RaySolidQueryStatus.Unsupported);
        assertThat(crossings).isEqualTo(RayCrossingSupport.Unsupported);
    }

    @Test
    void given_aMinimalGeometry_when_pointsAndBoxesAreClassified_then_areUnsupported()
    {
        // 1. Arrange
        Vector3Dd p = new Vector3Dd(0.5, 0.5, 0.5);

        // Action
        GeometryContainment point = geometry.classifyPoint(p, 0.1);
        GeometryContainment certified = geometry.classifyPointCertified(p, 0.1);
        GeometryContainment box = geometry.classifyBoxCertified(p, p);
        int legacy = geometry.doContainmentTest(p, 0.1);

        // Assert
        assertThat(point).isEqualTo(GeometryContainment.Unsupported);
        assertThat(certified).isEqualTo(GeometryContainment.Unsupported);
        assertThat(box).isEqualTo(GeometryContainment.Unsupported);
        assertThat(legacy).isEqualTo(Geometry.OUTSIDE);
    }

    @Test
    void given_aMinimalGeometry_when_intersectedWithWorkspace_then_usesTheSimpleQuery()
    {
        // Action
        boolean hit = geometry.doIntersectionFirstHit(ray, null, new RayQueryWorkspace());

        // Assert
        assertThat(hit).isTrue();
        assertThat(geometry.queries).isEqualTo(1);
    }

    @Test
    void given_aMinimalGeometry_when_otherDefaultsAreUsed_then_haveNoEffect()
    {
        // 1. Arrange
        RayHit hit = new RayHit();
        Vector3Dd pointBefore = hit.getPoint();

        // Action
        geometry.doExtraInformation(ray, 1, hit);
        int hiddenBy = geometry.computeQuantitativeInvisibility(
            new Vector3Dd(0, 0, 5), new Vector3Dd(0, 0, -5));
        Geometry copy = geometry.copyGeometry();

        // Assert
        assertThat(hit.getPoint()).isSameAs(pointBefore);
        assertThat(hiddenBy).isZero();
        assertThat(copy).isNull();
    }
}
