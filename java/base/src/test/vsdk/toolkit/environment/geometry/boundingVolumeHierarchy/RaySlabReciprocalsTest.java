package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/RaySlabReciprocalsTest.cpp`;
each test method has the name of its cpp test.
*/
class RaySlabReciprocalsTest
{
    @Test
    void DegenerateComponentsUseTheOriginTest()
    {
        // 1. Arrange
        RaySlabReciprocals r = new RaySlabReciprocals(new Vector3Dd(2.0, 5e-13, -4.0));

        // Action
        RaySlabReciprocals edge = new RaySlabReciprocals(new Vector3Dd(1e-12, -1e-12, 0.0));

        // Assert
        expectDoubleEq(0.5, r.getInverseX());
        assertThat(r.isDegenerateX()).isFalse();
        assertThat(r.isDegenerateY()).isTrue();
        assertThat(r.getInverseY()).isEqualTo(0.0);
        expectDoubleEq(-0.25, r.getInverseZ());
        assertThat(r.isDegenerateZ()).isFalse();
        assertThat(edge.isDegenerateX()).isFalse();
        assertThat(edge.isDegenerateY()).isFalse();
        assertThat(edge.isDegenerateZ()).isTrue();
    }
}
