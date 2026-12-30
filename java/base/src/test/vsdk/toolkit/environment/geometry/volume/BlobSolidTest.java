package vsdk.toolkit.environment.geometry.volume;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.RayCrossingTestCollector;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingKind;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/BlobSolidTest.cpp`;
each test method has the name of its cpp test.
*/
class BlobSolidTest
{
    @Test
    void SingleComponentIsTheThresholdSphere()
    {
        // 1. Arrange
        // (1 - d^2/4)^2 > 0.5 inside d^2 < 4 (1 - sqrt(0.5)).
        final double radius = Math.sqrt(4.0*(1.0 - Math.sqrt(0.5)));

        for ( int sturm = 0; sturm < 2; ++sturm ) {
            BlobSolid blob = new BlobSolid(0.5, sturm != 0);
            blob.addComponent(new BlobComponent(new Vector3Dd(0, 0, 0), 2.0, 1.0));
            final Ray ray = Ray.fromAffine(new Vector3Dd(-5, 0, 0), new Vector3Dd(1, 0, 0));
            RaySolidClassification classification = new RaySolidClassification();
            RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);

            // Action
            final RaySolidQueryStatus status =
                blob.classifyRay(ray, new RayCrossingQuery(0, 20), classification);
            final boolean hitFound = blob.doIntersectionFirstHit(ray, hit);
            final GeometryContainment firstContainment =
                blob.classifyPointCertified(new Vector3Dd(0, 0, 0), 0.1);
            final GeometryContainment secondContainment =
                blob.classifyPointCertified(new Vector3Dd(3, 0, 0), 0.5);
            final GeometryContainment thirdContainment =
                blob.classifyPointCertified(new Vector3Dd(0, radius, 0), 0.01);

            // Assert
            assertThat(status).isEqualTo(RaySolidQueryStatus.Supported);
            assertThat(classification.getBoundaries()).hasSize(2);
            expectNear(classification.getBoundaries().get(0).getT(), 5 - radius, 1e-9);
            expectNear(classification.getBoundaries().get(1).getT(), 5 + radius, 1e-9);
            assertThat(classification.getInsideSegments().get(0)).isFalse();
            assertThat(classification.getInsideSegments().get(1)).isTrue();
            assertThat(hitFound).isTrue();
            expectNear(hit.getNormal().x(), -1, 1e-12);
            assertThat(firstContainment).isEqualTo(GeometryContainment.Inside);
            assertThat(secondContainment).isEqualTo(GeometryContainment.Outside);
            assertThat(thirdContainment).isEqualTo(GeometryContainment.Boundary);
        }
    }

    @Test
    void OverlappingComponentsMergeAndBoundsFollowStrengthSigns()
    {
        // 1. Arrange
        BlobSolid blob = new BlobSolid(0.6, false);
        blob.addComponent(new BlobComponent(new Vector3Dd(-0.8, 0, 0), 1.5, 1.0));
        blob.addComponent(new BlobComponent(new Vector3Dd(0.8, 0, 0), 1.5, 1.0));
        RayCrossingTestCollector crossings = new RayCrossingTestCollector();
        GeometryBounds bounds = new GeometryBounds();

        // Action
        RayCrossingSupport crossingSupport =
            blob.emitRayCrossings(Ray.fromAffine(new Vector3Dd(-5, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, Double.POSITIVE_INFINITY), crossings);
        GeometryContainment containment = blob.classifyPoint(new Vector3Dd(0, 0, 0), 0);
        blob.getBounds(bounds);

        // Assert
        assertThat(crossingSupport).isEqualTo(RayCrossingSupport.Supported);
        assertThat(crossings.roots).hasSize(2);
        assertThat(crossings.kinds.get(0)).isEqualTo(RayCrossingKind.Entering);
        assertThat(crossings.kinds.get(1)).isEqualTo(RayCrossingKind.Leaving);
        assertThat(containment).isEqualTo(GeometryContainment.Inside);
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Finite);
        assertThat(bounds.getMinimum().x()).isLessThanOrEqualTo(-2.3);
        assertThat(bounds.getMaximum().x()).isGreaterThanOrEqualTo(2.3);
        assertThat(bounds.getMaximum().x()).isLessThanOrEqualTo(2.3 + 1e-12);

        // Action
        blob.addComponent(new BlobComponent(new Vector3Dd(10, 0, 0), 1.0, -1.0));
        blob.getBounds(bounds);

        // Assert
        assertThat(bounds.getMaximum().x()).isLessThanOrEqualTo(2.3 + 1e-12);

        // Action
        BlobSolid everywhere = new BlobSolid(-0.1, false);
        everywhere.addComponent(new BlobComponent(new Vector3Dd(0, 0, 0), 1.0, 1.0));
        everywhere.getBounds(bounds);

        // Assert
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Unbounded);
        assertThat(new BlobComponent(new Vector3Dd(0, 0, 0), 1e-6, 1.0).isDegenerate()).isTrue();
    }
}
