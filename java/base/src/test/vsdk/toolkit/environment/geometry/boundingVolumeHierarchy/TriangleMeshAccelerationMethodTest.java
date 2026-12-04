package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethodTest.cpp`;
each test method has the name of its cpp test.
*/
class TriangleMeshAccelerationMethodTest
{
    @Test
    void NamesRoundTrip()
    {
        for ( int code = 0; code < TriangleMeshAccelerationMethodUtil.COUNT; code++ ) {
            // 1. Arrange
            final TriangleMeshAccelerationMethod method =
                TriangleMeshAccelerationMethodUtil.fromCode(code);
            TriangleMeshAccelerationMethod[] parsed = {TriangleMeshAccelerationMethod.BRUTE_FORCE};

            // Action
            final boolean parsedFromNameSucceeded = TriangleMeshAccelerationMethodUtil.fromName(
                TriangleMeshAccelerationMethodUtil.name(method), parsed);

            // Assert
            expectTrue(parsedFromNameSucceeded);
            expectTrue(parsed[0] == method);
        }

        // Action
        TriangleMeshAccelerationMethod[] unused = {TriangleMeshAccelerationMethod.BRUTE_FORCE};
        final boolean unusedFromNameSucceeded =
            TriangleMeshAccelerationMethodUtil.fromName("octree", unused);
        final TriangleAccelerationStructure created = TriangleAccelerationStructure.create(
            TriangleMeshAccelerationMethod.BRUTE_FORCE);

        // Assert
        expectFalse(unusedFromNameSucceeded);
        expectTrue(created == null);

        // Action
        TriangleMeshAccelerationMethod[] voxel = {TriangleMeshAccelerationMethod.BRUTE_FORCE};
        final boolean voxelFromNameSucceeded =
            TriangleMeshAccelerationMethodUtil.fromName("voxel", voxel);
        TriangleAccelerationStructure grid = TriangleAccelerationStructure.create(voxel[0]);

        // Assert
        expectTrue(voxelFromNameSucceeded);
        assertThat(grid).isNotNull();
        expectTrue(grid.getMethod() == TriangleMeshAccelerationMethod.VOXEL_GRID);
    }
}
