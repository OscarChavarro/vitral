package vsdk.toolkit.environment.geometry.element;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.geometry.volume.Torus;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/element/RaySolidClassificationTest.cpp`;
each test method has the name of its cpp test.
*/
class RaySolidClassificationTest
{
    @Test
    void NonunitRayAndClippedInterior()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        Ray ray = Ray.fromAffine(new Vector3Dd(-3,0,0), new Vector3Dd(2,0,0));
        RaySolidClassification result = new RaySolidClassification();

        // Action
        RaySolidQueryStatus firstStatus = sphere.classifyRay(ray, new RayCrossingQuery(0,4), result);

        // Assert
        assertThat(firstStatus).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(result.getBoundaries()).hasSize(2);
        expectDoubleEq(1, result.getBoundaries().get(0).getT());
        expectDoubleEq(2, result.getBoundaries().get(1).getT());
        assertThat(result.getBoundaries().get(0).getGeometry()).isSameAs(sphere);
        assertThat(result.getBoundaries().get(0).isNormalReversed()).isFalse();
        assertThat(result.getInsideSegments()).hasSize(3);
        assertThat(result.getInsideSegments().get(0)).isEqualTo(false);
        assertThat(result.getInsideSegments().get(1)).isEqualTo(true);
        assertThat(result.getInsideSegments().get(2)).isEqualTo(false);

        // Action
        RaySolidQueryStatus secondStatus =
            sphere.classifyRay(ray, new RayCrossingQuery(1.25,1.75), result);

        // Assert
        assertThat(secondStatus).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(result.getBoundaries()).isEmpty();
        assertThat(result.getInsideSegments()).hasSize(1);
        assertThat(result.getInsideSegments().get(0)).isEqualTo(true);
    }

    @Test
    void InteriorStartAndEndpointLimitingStates()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        Ray ray = Ray.fromAffine(new Vector3Dd(0,0,0), new Vector3Dd(2,0,0));
        RaySolidClassification result = new RaySolidClassification();

        // Action
        sphere.classifyRay(ray, new RayCrossingQuery(0,2), result);

        // Assert
        assertThat(result.getBoundaries()).hasSize(1);
        expectDoubleEq(0.5, result.getBoundaries().get(0).getT());
        assertThat(result.getInsideSegments()).hasSize(2);
        assertThat(result.getInsideSegments().get(0)).isEqualTo(true);
        assertThat(result.getInsideSegments().get(1)).isEqualTo(false);

        // Action
        ray = ray.withOrigin(new Vector3Dd(-3,0,0));
        sphere.classifyRay(ray, new RayCrossingQuery(1,2), result);

        // Assert
        assertThat(result.getBoundaries()).hasSize(2);
        assertThat(result.getInsideSegments()).hasSize(3);
        assertThat(result.getInsideSegments().get(0)).isEqualTo(false);
        assertThat(result.getInsideSegments().get(1)).isEqualTo(true);
        assertThat(result.getInsideSegments().get(2)).isEqualTo(false);

        // Action
        sphere.classifyRay(ray, new RayCrossingQuery(2,3), result);

        // Assert
        assertThat(result.getBoundaries()).hasSize(1);
        expectDoubleEq(2, result.getBoundaries().get(0).getT());
        assertThat(result.getInsideSegments()).hasSize(2);
        assertThat(result.getInsideSegments().get(0)).isEqualTo(true);
        assertThat(result.getInsideSegments().get(1)).isEqualTo(false);
    }

    @Test
    void TangencyIsASurfaceEventButNotAnInterior()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        Ray ray = new Ray(new Vector3Dd(-2,1,0), new Vector3Dd(1,0,0));
        RayCrossingTestCollector crossings = new RayCrossingTestCollector();
        sphere.emitRayCrossings(ray, new RayCrossingQuery(0,4), crossings);
        RaySolidClassification result = new RaySolidClassification();

        // Action
        RaySolidQueryStatus status = sphere.classifyRay(ray, new RayCrossingQuery(0,4), result);

        // Assert
        assertThat(crossings.roots).hasSize(1);
        assertThat(crossings.kinds.get(0)).isEqualTo(RayCrossingKind.Tangent);
        assertThat(status).isEqualTo(RaySolidQueryStatus.Supported);
        assertThat(result.getBoundaries()).isEmpty();
        assertThat(result.getInsideSegments()).hasSize(1);
        assertThat(result.getInsideSegments().get(0)).isEqualTo(false);
    }

    @Test
    void MissAndUnboundedInterval()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        RaySolidClassification result = new RaySolidClassification();
        Ray ray = new Ray(new Vector3Dd(-3,2,0), new Vector3Dd(1,0,0));
        final double inf = Double.POSITIVE_INFINITY;

        // Action
        sphere.classifyRay(ray, new RayCrossingQuery(0,4), result);

        // Assert
        assertThat(result.getBoundaries()).isEmpty();
        assertThat(result.getInsideSegments()).hasSize(1);
        assertThat(result.getInsideSegments().get(0)).isEqualTo(false);

        // Action
        ray = ray.withOrigin(new Vector3Dd(-3,0,0));
        sphere.classifyRay(ray, new RayCrossingQuery(-inf,inf), result);

        // Assert
        assertThat(result.getBoundaries()).hasSize(2);
        expectDoubleEq(2, result.getBoundaries().get(0).getT());
        expectDoubleEq(4, result.getBoundaries().get(1).getT());
        assertThat(result.getInsideSegments()).hasSize(3);
        assertThat(result.getInsideSegments().get(0)).isEqualTo(false);
        assertThat(result.getInsideSegments().get(1)).isEqualTo(true);
        assertThat(result.getInsideSegments().get(2)).isEqualTo(false);
    }

    @Test
    void InvalidUnsupportedAndIndeterminateClearReusedResult()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        Torus unsupported = new Torus(2,1);
        Ray ray = new Ray(new Vector3Dd(-3,0,0), new Vector3Dd(1,0,0));
        RaySolidClassification result = new RaySolidClassification();
        sphere.classifyRay(ray, new RayCrossingQuery(0,4), result);
        final RayCrossingQuery[] invalidQueries = {new RayCrossingQuery(4,0), new RayCrossingQuery(1,1),
                new RayCrossingQuery(0,4,0.001), new RayCrossingQuery(0,4,0,0.001),
                new RayCrossingQuery(Double.NaN,4)};

        // Action
        final RaySolidQueryStatus firstStatus =
            unsupported.classifyRay(ray, new RayCrossingQuery(0,4), result);

        // Assert
        assertThat(firstStatus).isEqualTo(RaySolidQueryStatus.Unsupported);
        assertThat(result.getBoundaries()).isEmpty();
        assertThat(result.getInsideSegments()).isEmpty();

        for ( final RayCrossingQuery query : invalidQueries ) {
            // 1. Arrange
            sphere.classifyRay(ray, new RayCrossingQuery(0,4), result);

            // Action
            final RaySolidQueryStatus secondStatus = sphere.classifyRay(ray, query, result);

            // Assert
            assertThat(secondStatus).isEqualTo(RaySolidQueryStatus.InvalidInput);
            assertThat(result.getBoundaries()).isEmpty();
            assertThat(result.getInsideSegments()).isEmpty();
        }

        // Action
        ray = ray.withDirection(new Vector3Dd(0,0,0));
        final RaySolidQueryStatus thirdStatus =
            sphere.classifyRay(ray, new RayCrossingQuery(0,4), result);
        ray = ray.withDirection(new Vector3Dd(1e300,0,0));
        final RaySolidQueryStatus fourthStatus =
            sphere.classifyRay(ray, new RayCrossingQuery(0,4), result);

        // Assert
        assertThat(thirdStatus).isEqualTo(RaySolidQueryStatus.InvalidInput);
        assertThat(fourthStatus).isEqualTo(RaySolidQueryStatus.Indeterminate);
        assertThat(result.getInsideSegments()).isEmpty();
    }

    @Test
    void UnrepresentableRadiusIsNotReportedAsEmpty()
    {
        // 1. Arrange
        Sphere tiny = new Sphere(1e-300);
        Ray ray = new Ray(new Vector3Dd(0,0,0), new Vector3Dd(1,0,0));
        RaySolidClassification result = new RaySolidClassification();

        // Action
        RaySolidQueryStatus status =
            tiny.classifyRay(ray, new RayCrossingQuery(-1e-301,1e-301), result);

        // Assert
        assertThat(status).isEqualTo(RaySolidQueryStatus.Indeterminate);
        assertThat(result.getBoundaries()).isEmpty();
        assertThat(result.getInsideSegments()).isEmpty();
    }

    /**
    The cpp test also checks that `boundaries.data()` and
    `insideSegments.data()` keep their storage after a reuse; Java lists do
    not expose their storage, so those two checks are not ported.
    */
    @Test
    void NativeListsRetainCapacityAndCopiesAreIndependent()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        Ray ray = new Ray(new Vector3Dd(-3,0,0), new Vector3Dd(1,0,0));
        RaySolidClassification result = new RaySolidClassification();

        // Action
        sphere.classifyRay(ray, new RayCrossingQuery(0,5), result);

        // Assert
        assertThat(result.getBoundaries()).hasSize(2);

        // Action
        RaySolidClassification copied = new RaySolidClassification(result);
        RaySolidClassification assigned = new RaySolidClassification();
        assigned.assign(result);
        sphere.classifyRay(ray, new RayCrossingQuery(2.5,3.5), result);

        // Assert
        assertThat(result.getBoundaries()).isEmpty();
        assertThat(copied.getBoundaries()).hasSize(2);
        assertThat(assigned.getBoundaries()).hasSize(2);

        // Action
        copied.getBoundaries().get(0).setT(99);

        // Assert
        expectDoubleEq(2, assigned.getBoundaries().get(0).getT());
        assertThat(copied.getInsideSegments()).hasSize(3);
        assertThat(result.getInsideSegments()).hasSize(1);
        assertThat(result.getInsideSegments().get(0)).isTrue();
    }

    @Test
    void JavaDoubleClassifiesSpecialValues()
    {
        // Action / Assert
        assertThat(Double.isNaN(Double.NaN)).isTrue();
        assertThat(Double.isFinite(Double.NaN)).isFalse();
        assertThat(Double.isFinite(Double.POSITIVE_INFINITY)).isFalse();
        assertThat(Double.isFinite(Double.NEGATIVE_INFINITY)).isFalse();
        assertThat(Double.isFinite(Double.MAX_VALUE)).isTrue();
        assertThat(Double.isFinite(Double.MIN_VALUE)).isTrue();
        assertThat(Double.isNaN(0)).isFalse();
    }
}
