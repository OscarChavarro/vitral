package vsdk.toolkit.environment.geometry.volume;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.RayCrossingTestCollector;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossingKind;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/PolynomialSurfaceTest.cpp`;
each test method has the name of its cpp test.
*/
class PolynomialSurfaceTest
{
    @Test
    void TermIndicesFollowPovRayOrderAndRoundTrip()
    {
        // Action / Assert
        assertThat(PolynomialSurface.getTermIndex(4, 4, 0, 0)).isEqualTo(0);
        assertThat(PolynomialSurface.getTermIndex(4, 1, 3, 0)).isEqualTo(10);
        assertThat(PolynomialSurface.getTermIndex(4, 0, 0, 0)).isEqualTo(34);
        assertThat(PolynomialSurface.getTermIndex(2, 1, 1, 1)).isEqualTo(-1);
        assertThat(PolynomialSurface.getTermIndex(3, -1, 0, 0)).isEqualTo(-1);

        for ( int order = PolynomialSurface.MINIMUM_ORDER; order <= PolynomialSurface.MAXIMUM_ORDER; ++order ) {
            for ( int i = 0; i < PolynomialSurface.getTermCount(order); ++i ) {
                // 1. Arrange
                int[] x = {0}, y = {0}, z = {0}, w = {0};

                // Action
                PolynomialSurface.getTermPowers(order, i, x, y, z, w);

                // Assert
                assertThat(x[0] + y[0] + z[0] + w[0]).isEqualTo(order);
                assertThat(PolynomialSurface.getTermIndex(order, x[0], y[0], z[0])).isEqualTo(i);
            }
        }

        // Action / Assert
        assertThatThrownBy(() -> new PolynomialSurface(1, false)).isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> new PolynomialSurface(8, false)).isInstanceOf(IllegalArgumentException.class);
    }

    @Test
    void RayPolynomialsReproduceTheFieldAlongTheRay()
    {
        // 1. Arrange
        PolynomialSurface quartic = new PolynomialSurface(4, false);
        for ( int i = 0; i < 35; ++i ) quartic.getCoefficients()[i] = 0.25*((i*7)%11) - 1.0;
        final Vector3Dd origin = new Vector3Dd(0.3, -0.7, 1.1), direction = new Vector3Dd(0.48, 0.6, 0.64);
        double[] special = new double[5], general = new double[5];

        // Action
        quartic.getQuarticRayPolynomial(origin, direction, special);
        quartic.getRayPolynomial(origin, direction, general, 0.0);

        for ( double t = -2; t <= 2; t += 0.5 ) {
            // Assert
            final double expected = quartic.evaluate(origin.add(direction.multiply(t)));
            expectNear(ImplicitSolidTestFactory.evaluateUnivariate(special, 4, t), expected, 1e-9*(1 + Math.abs(expected)));
            expectNear(ImplicitSolidTestFactory.evaluateUnivariate(general, 4, t), expected, 1e-9*(1 + Math.abs(expected)));
        }
    }

    @Test
    void TorusCrossingsClassificationAndDetail()
    {
        for ( int sturm = 0; sturm < 2; ++sturm ) {
            // 1. Arrange
            final PolynomialSurface solid = ImplicitSolidTestFactory.createTorus(sturm != 0);
            final Ray ray = Ray.fromAffine(new Vector3Dd(-5, 0, 0), new Vector3Dd(2, 0, 0));
            final RayCrossingQuery query = new RayCrossingQuery(0, Double.POSITIVE_INFINITY);
            RayCrossingTestCollector crossings = new RayCrossingTestCollector();
            final double[] expected = {1.25, 1.75, 3.25, 3.75};
            RaySolidClassification classification = new RaySolidClassification();

            RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
            RayBoundary boundary = new RayBoundary();

            // Action
            final RayCrossingSupport crossingSupport =
                solid.emitRayCrossings(ray, query, crossings);
            final RaySolidQueryStatus status = solid.classifyRay(ray, query, classification);
            final RayFirstHitStatus firstHitStatus = solid.queryFirstHit(ray, query, hit, boundary);
            final RayFirstHitStatus secondHitStatus =
                solid.queryFirstHit(new Ray(new Vector3Dd(0, 0, 5), new Vector3Dd(0, 0, -1)), query, null);

            // Assert
            assertThat(crossingSupport).isEqualTo(RayCrossingSupport.Supported);
            assertThat(crossings.roots).hasSize(4);
            for ( int i = 0; i < 4; ++i ) {
                expectNear(crossings.roots.get(i), expected[i], 1e-9);
                assertThat(crossings.kinds.get(i))
                    .isEqualTo(i % 2 == 0 ? RayCrossingKind.Entering : RayCrossingKind.Leaving);
            }
            assertThat(status).isEqualTo(RaySolidQueryStatus.Supported);
            assertThat(classification.getBoundaries()).hasSize(4);
            assertThat(classification.getInsideSegments()).hasSize(5);
            for ( int i = 0; i < 5; ++i ) assertThat(classification.getInsideSegments().get(i)).isEqualTo(i % 2 == 1);
            assertThat(firstHitStatus).isEqualTo(RayFirstHitStatus.Hit);
            expectNear(boundary.getT(), 1.25, 1e-9);
            expectNear(hit.getPoint().x(), -2.5, 1e-9);
            expectNear(hit.getNormal().x(), -1, 1e-9);
            assertThat(secondHitStatus).isEqualTo(RayFirstHitStatus.Miss);
        }
    }

    @Test
    void CertifiedContainmentAndUnboundedBounds()
    {
        // 1. Arrange
        final PolynomialSurface solid = ImplicitSolidTestFactory.createTorus(false);
        GeometryBounds bounds = new GeometryBounds();

        // Action
        final GeometryContainment firstContainment =
            solid.classifyPointCertified(new Vector3Dd(2, 0, 0), 0.1);
        final GeometryContainment secondContainment =
            solid.classifyPointCertified(new Vector3Dd(0, 0, 0), 0.1);
        final GeometryContainment thirdContainment =
            solid.classifyPointCertified(new Vector3Dd(2.5, 0, 0), 0.01);
        final GeometryContainment fourthContainment = solid.classifyPoint(new Vector3Dd(0, 2, 0.2), 0);
        final GeometryContainment fifthContainment =
            solid.classifyBoxCertified(new Vector3Dd(0, 0, 3), new Vector3Dd(0.5, 0.5, 0.5));
        solid.getBounds(bounds);

        // Assert
        assertThat(firstContainment).isEqualTo(GeometryContainment.Inside);
        assertThat(secondContainment).isEqualTo(GeometryContainment.Outside);
        assertThat(thirdContainment).isEqualTo(GeometryContainment.Boundary);
        assertThat(fourthContainment).isEqualTo(GeometryContainment.Inside);
        assertThat(fifthContainment).isEqualTo(GeometryContainment.Outside);
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Unbounded);
    }

    @Test
    void SexticUsesTheGeneralExpansion()
    {
        // 1. Arrange
        // |p|^6 - 1: the unit sphere written as an order 6 polynomial.
        PolynomialSurface solid = new PolynomialSurface(6, false);
        double[] a = solid.getCoefficients();
        a[PolynomialSurface.getTermIndex(6, 6, 0, 0)] = 1;
        a[PolynomialSurface.getTermIndex(6, 0, 6, 0)] = 1;
        a[PolynomialSurface.getTermIndex(6, 0, 0, 6)] = 1;
        a[PolynomialSurface.getTermIndex(6, 4, 2, 0)] = 3;
        a[PolynomialSurface.getTermIndex(6, 4, 0, 2)] = 3;
        a[PolynomialSurface.getTermIndex(6, 2, 4, 0)] = 3;
        a[PolynomialSurface.getTermIndex(6, 0, 4, 2)] = 3;
        a[PolynomialSurface.getTermIndex(6, 2, 0, 4)] = 3;
        a[PolynomialSurface.getTermIndex(6, 0, 2, 4)] = 3;
        a[PolynomialSurface.getTermIndex(6, 2, 2, 2)] = 6;
        a[PolynomialSurface.getTermIndex(6, 0, 0, 0)] = -1;
        RaySolidClassification classification = new RaySolidClassification();

        // Action
        RaySolidQueryStatus firstStatus =
            solid.classifyRay(new Ray(new Vector3Dd(-3, 0.6, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 10), classification);

        // Assert
        assertThat(firstStatus).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(classification.getBoundaries()).hasSize(2);
        expectNear(classification.getBoundaries().get(0).getT(), 2.2, 1e-8);
        expectNear(classification.getBoundaries().get(1).getT(), 3.8, 1e-8);

        // Action
        RaySolidQueryStatus secondStatus =
            solid.classifyRay(new Ray(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(Double.NEGATIVE_INFINITY, 10), classification);

        // Assert
        assertThat(secondStatus).isEqualTo(RaySolidQueryStatus.Unsupported);
    }
}
