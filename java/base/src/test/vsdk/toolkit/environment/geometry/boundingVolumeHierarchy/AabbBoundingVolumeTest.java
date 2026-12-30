package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;

import static org.assertj.core.api.Assertions.assertThat;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBoundingVolumeTest.cpp`;
each test method has the name of its cpp test.
*/
class AabbBoundingVolumeTest
{
    @Test
    void FiltersAreConservativeAndCopiesAreIndependent()
    {
        // 1. Arrange
        AabbBoundingVolume volume = new AabbBoundingVolume(new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));
        final PreRayHitElement filter = volume;
        Ray hit = new Ray(new Vector3Dd(-5, 0, 0), new Vector3Dd(1, 0, 0));
        Ray miss = new Ray(new Vector3Dd(-5, 3, 0), new Vector3Dd(1, 0, 0));

        // Action
        final boolean hitMayIntersect = filter.mayIntersect(hit);
        final boolean missMayIntersect = filter.mayIntersect(miss);
        final boolean firstMayIntersectBefore = filter.mayIntersectBefore(hit, 4.0);
        final boolean secondMayIntersectBefore = filter.mayIntersectBefore(hit, 3.0);
        final boolean isContained = volume.containsPoint(new Vector3Dd(0, 0, 0), 0.0);
        BoundingVolumeHierarchy copy = volume.copy();
        final AxisAlignedBoundingBox axisAlignedExtent = copy.axisAlignedExtent();

        // Assert
        assertThat(hitMayIntersect).isTrue();
        assertThat(missMayIntersect).isFalse();
        assertThat(firstMayIntersectBefore).isTrue();
        assertThat(secondMayIntersectBefore).isFalse();
        assertThat(isContained).isTrue();
        assertThat(axisAlignedExtent.getMax()).isEqualTo(new Vector3Dd(1, 1, 1));
        assertThat(copy.isUnbounded()).isFalse();
        assertThat(new AabbBoundingVolume().isUnbounded()).isTrue();
    }
}
