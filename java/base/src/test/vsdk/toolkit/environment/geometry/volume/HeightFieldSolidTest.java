package vsdk.toolkit.environment.geometry.volume;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/HeightFieldSolidTest.cpp`;
each test method has the name of its cpp test.
*/
class HeightFieldSolidTest
{
    @Test
    void PlaneFieldHasExactCrossingsNormalAndContainment()
    {
        // 1. Arrange
        final HeightFieldSolid solid = HeightFieldTestFactory.createPlane();
        final Ray ray = Ray.fromAffine(new Vector3Dd(1.3, 10, 2.6), new Vector3Dd(0, -1, 0));
        RaySolidClassification classification = new RaySolidClassification();

        RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        final double length = Math.sqrt(0.25 + 1 + 0.0625);

        // Action
        final RaySolidQueryStatus rayStatus =
            solid.classifyRay(ray, new RayCrossingQuery(0, Double.POSITIVE_INFINITY), classification);
        final RayFirstHitStatus hitStatus =
            solid.queryFirstHit(ray, new RayCrossingQuery(0, Double.POSITIVE_INFINITY), hit);

        // Assert
        assertThat(solid.isValid()).isTrue();
        assertThat(rayStatus).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(classification.getBoundaries()).hasSize(2);
        expectNear(classification.getBoundaries().get(0).getT(), 10 - 2.3, 1e-12);
        assertThat(classification.getBoundaries().get(0).getSurfaceIndex()).isEqualTo(0);
        expectNear(classification.getBoundaries().get(1).getT(), 10, 1e-12);
        assertThat(classification.getBoundaries().get(1).getSurfaceIndex()).isEqualTo(3);
        assertThat(classification.getInsideSegments()).hasSize(3);
        assertThat(classification.getInsideSegments().get(0)).isFalse();
        assertThat(classification.getInsideSegments().get(1)).isTrue();
        assertThat(classification.getInsideSegments().get(2)).isFalse();
        assertThat(hitStatus).isEqualTo(RayFirstHitStatus.Hit);
        expectNear(hit.getNormal().x(), -0.5/length, 1e-12);
        expectNear(hit.getNormal().y(), 1/length, 1e-12);
        expectNear(hit.getNormal().z(), -0.25/length, 1e-12);

        // Action
        // The PovRay traversal agrees on a slanted ray.
        final Ray slanted = Ray.fromAffine(new Vector3Dd(1.3, 10, 2.6), new Vector3Dd(0.1, -1, -0.05));
        final RaySolidQueryStatus slantedStatus =
            solid.classifyRay(slanted, new RayCrossingQuery(0, Double.POSITIVE_INFINITY), classification);
        double[] depth = {0};
        final HeightFieldTraceResult firstTrace =
            solid.traceFirstHit(new Vector3Dd(1.3, 10, 2.6), new Vector3Dd(0.1, -1, -0.05), depth);

        // Assert
        assertThat(slantedStatus).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(classification.getBoundaries()).isNotEmpty();
        assertThat(firstTrace).isEqualTo(HeightFieldTraceResult.Hit);
        expectNear(depth[0], classification.getBoundaries().get(0).getT(), 1e-9);

        // Action
        final HeightFieldTraceResult secondTrace =
            solid.traceFirstHit(new Vector3Dd(1.3, 10, 2.6), new Vector3Dd(0, 1, 0), depth);
        final GeometryContainment firstContainment = solid.classifyPoint(new Vector3Dd(1.3, 1, 2.6), 0);
        final GeometryContainment secondContainment =
            solid.classifyPoint(new Vector3Dd(1.3, 3, 2.6), 0);
        final GeometryContainment thirdContainment =
            solid.classifyPointCertified(new Vector3Dd(1.3, 1, 2.6), 1e-6);
        final GeometryContainment fourthContainment =
            solid.classifyPointCertified(new Vector3Dd(1.3, 3.9, 2.6), 1e-6);
        final GeometryContainment fifthContainment =
            solid.classifyPointCertified(new Vector3Dd(1.3, 2.3, 2.6), 1e-6);
        final GeometryContainment sixthContainment = solid.classifyPoint(new Vector3Dd(3.5, 1, 2), 0);

        GeometryBounds bounds = new GeometryBounds();
        solid.getBounds(bounds);

        // Assert
        assertThat(secondTrace).isEqualTo(HeightFieldTraceResult.MissedBounds);
        assertThat(firstContainment).isEqualTo(GeometryContainment.Inside);
        assertThat(secondContainment).isEqualTo(GeometryContainment.Outside);
        assertThat(thirdContainment).isEqualTo(GeometryContainment.Inside);
        assertThat(fourthContainment).isEqualTo(GeometryContainment.Outside);
        assertThat(fifthContainment).isEqualTo(GeometryContainment.Boundary);
        assertThat(sixthContainment).isEqualTo(GeometryContainment.Outside);
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Finite);
        expectDoubleEq(bounds.getMaximum().y(), 1 + 1.5 + 0.75);
    }

    @Test
    void TraversalAndExactClassificationAgreeOnHills()
    {
        // 1. Arrange
        final HeightFieldSolid solid = HeightFieldTestFactory.createHills();
        long compared = 0;

        // Action / Assert
        for ( int i = 0; i < 400; ++i ) {
            final Vector3Dd origin = new Vector3Dd(-3 + 0.055*i, 9, 1.013 + 0.037*i);
            final Vector3Dd direction = new Vector3Dd(Math.cos(0.3*i), -1.1 - 0.4*Math.sin(0.7*i), Math.sin(0.3*i));
            final Ray ray = Ray.fromAffine(origin, direction);
            RaySolidClassification classification = new RaySolidClassification();
            assertThat(solid.classifyRay(ray, new RayCrossingQuery(0, Double.POSITIVE_INFINITY), classification))
                .as("" + i).isEqualTo(RaySolidQueryStatus.Supported);
            // Membership between boundaries matches point containment.
            for ( int k = 0; k + 1 < classification.getBoundaries().size(); ++k ) {
                final double t = 0.5*(classification.getBoundaries().get(k).getT() + classification.getBoundaries().get(k + 1).getT());
                final GeometryContainment c = solid.classifyPoint(origin.add(direction.multiply(t)), 0);
                assertThat(c == GeometryContainment.Inside).as("" + i)
                    .isEqualTo(classification.getInsideSegments().get(k + 1));
            }
            double[] depth = {0};
            if ( solid.traceFirstHit(origin, direction, depth) != HeightFieldTraceResult.Hit ) continue;
            // The PovRay traversal may report hits on cells just outside the box.
            final Vector3Dd p = origin.add(direction.multiply(depth[0]));
            if ( p.x() < 1 || p.x() > 15 || p.z() < 1 || p.z() > 15 ) continue;
            assertThat(classification.getBoundaries()).as("" + i).isNotEmpty();
            final RayBoundary first = classification.getBoundaries().get(0);
            if ( first.getSurfaceIndex() != 0 ) continue;
            expectNear(depth[0], first.getT(), 1e-6*(1 + first.getT()), "" + i);
            ++compared;
        }

        // Assert
        assertThat(compared).isGreaterThan(150);
    }

    @Test
    void CertifiedBoxesAndInvalidGrids()
    {
        // 1. Arrange
        final HeightFieldSolid solid = HeightFieldTestFactory.createPlane();
        HeightFieldSolid outside = new HeightFieldSolid(3, 3, new Vector3Dd(0, 0, 0), new Vector3Dd(4, 1, 2));
        RaySolidClassification classification = new RaySolidClassification();

        // Action
        final GeometryContainment firstContainment =
            solid.classifyBoxCertified(new Vector3Dd(2, 0.5, 2), new Vector3Dd(0.4, 0.2, 0.4));
        final GeometryContainment secondContainment =
            solid.classifyBoxCertified(new Vector3Dd(2, 4.6, 2), new Vector3Dd(0.4, 0.2, 0.4));
        final GeometryContainment thirdContainment =
            solid.classifyBoxCertified(new Vector3Dd(2, 2.5, 2), new Vector3Dd(0.4, 0.5, 0.4));
        final RaySolidQueryStatus status =
            outside.classifyRay(Ray.fromAffine(new Vector3Dd(1, 5, 1), new Vector3Dd(0, -1, 0)),
            new RayCrossingQuery(0, Double.POSITIVE_INFINITY), classification);

        // Assert
        assertThat(firstContainment).isEqualTo(GeometryContainment.Inside);
        assertThat(secondContainment).isEqualTo(GeometryContainment.Outside);
        assertThat(thirdContainment).isEqualTo(GeometryContainment.Indeterminate);
        assertThat(outside.isValid()).isFalse();
        assertThat(status).isEqualTo(RaySolidQueryStatus.Indeterminate);
    }
}
