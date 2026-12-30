package vsdk.toolkit.environment.geometry.element;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.geometry.volume.Torus;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/element/RayCrossingTest.cpp`;
each test method has the name of its cpp test. cpp `Ray`
setters become the `with*` copies of the immutable Java `Ray`.
*/
class RayCrossingTest
{
    @Test
    void SpherePreservesAffineParameterAndOrdersRoots()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        Ray ray = Ray.fromAffine(new Vector3Dd(-3,0,0), new Vector3Dd(2,0,0));
        RayCrossingTestCollector hits = new RayCrossingTestCollector();

        // Action
        RayCrossingSupport crossingSupport =
            sphere.emitRayCrossings(ray, new RayCrossingQuery(0,10), hits);

        // Assert
        assertThat(crossingSupport).isEqualTo(RayCrossingSupport.Supported);
        assertThat(hits.roots).hasSize(2);
        expectDoubleEq(1, hits.roots.get(0));
        expectDoubleEq(2, hits.roots.get(1));
        assertThat(hits.geometries.get(0)).isSameAs(sphere);
        assertThat(hits.kinds.get(0)).isEqualTo(RayCrossingKind.Entering);
        assertThat(hits.kinds.get(1)).isEqualTo(RayCrossingKind.Leaving);
    }

    @Test
    void InteriorTangentAndClippedIntervals()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(1);
        RayCrossingTestCollector inside = new RayCrossingTestCollector(),
            tangent = new RayCrossingTestCollector(),
            clipped = new RayCrossingTestCollector(),
            zero = new RayCrossingTestCollector();
        sphere.emitRayCrossings(new Ray(new Vector3Dd(0,0,0),new Vector3Dd(1,0,0)),
            new RayCrossingQuery(0,10), inside);
        sphere.emitRayCrossings(new Ray(new Vector3Dd(-2,1,0),new Vector3Dd(1,0,0)),
            new RayCrossingQuery(0,10), tangent);
        sphere.emitRayCrossings(new Ray(new Vector3Dd(-3,0,0),new Vector3Dd(1,0,0)),
            new RayCrossingQuery(2.5,3.5), clipped);
        Ray invalid = new Ray();
        invalid = invalid.withDirection(new Vector3Dd(0,0,0));

        // Action
        sphere.emitRayCrossings(invalid, new RayCrossingQuery(0,10), zero);

        // Assert
        assertThat(inside.roots).hasSize(1);
        expectDoubleEq(1, inside.roots.get(0));
        assertThat(tangent.roots).hasSize(1);
        expectDoubleEq(2, tangent.roots.get(0));
        assertThat(tangent.kinds.get(0)).isEqualTo(RayCrossingKind.Tangent);
        assertThat(clipped.roots).isEmpty();
        assertThat(zero.roots).isEmpty();
    }

    @Test
    void UnsupportedIsDifferentFromMiss()
    {
        // 1. Arrange
        Torus unsupported = new Torus(2,1);
        Sphere sphere = new Sphere(1);
        Ray ray = new Ray(new Vector3Dd(3,0,0), new Vector3Dd(1,0,0));
        RayCrossingTestCollector hits = new RayCrossingTestCollector();

        // Action
        RayCrossingSupport unsupportedCrossingSupport =
            unsupported.emitRayCrossings(ray, new RayCrossingQuery(0,10), hits);
        RayCrossingSupport sphereCrossingSupport =
            sphere.emitRayCrossings(ray, new RayCrossingQuery(0,10), hits);

        // Assert
        assertThat(unsupportedCrossingSupport).isEqualTo(RayCrossingSupport.Unsupported);
        assertThat(sphereCrossingSupport).isEqualTo(RayCrossingSupport.Supported);
        assertThat(hits.roots).isEmpty();
    }
}
