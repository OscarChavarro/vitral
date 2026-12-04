package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleAccelerationTestSupport.TriangleAccelerationTestRandom;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectLe;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchyTest.cpp`;
each test method has the name of its cpp test.
*/
class BinnedSahHierarchyTest
{
    // Leaf size parameter: leaves never exceed twice the requested size (they
    // may keep up to that when a split is not cheaper), and size 1 gives one
    // primitive per leaf on boxes that never share a centroid.
    @Test
    void MaximumLeafSizeIsHonored()
    {
        // 1. Arrange
        ArrayList<Double> boxes = new ArrayList<>();
        TriangleAccelerationTestRandom random = new TriangleAccelerationTestRandom(5);
        for ( int i = 0; i < 500; i++ ) {
            final double x = random.next() * 10, y = random.next() * 10, z = random.next() * 10;
            boxes.add(x); boxes.add(y); boxes.add(z);
            boxes.add(x + 0.1); boxes.add(y + 0.1); boxes.add(z + 0.1);
        }

        for ( int leafSize = 1; leafSize <= 8; leafSize *= 2 ) {
            BinnedSahHierarchy hierarchy = new BinnedSahHierarchy();
            int largest = 0;

            // Action
            hierarchy.build(boxes, leafSize);

            // Assert
            for ( int i = 0; i < hierarchy.getNodeCount(); i++ ) {
                if ( hierarchy.getCount(i) > largest ) largest = hierarchy.getCount(i);
            }
            expectLe(largest, 2 * leafSize, "" + leafSize);
            if ( leafSize == 1 ) {
                expectEq(1, largest);
                expectEq(2L * 500 - 1, hierarchy.getNodeCount());
            }
        }

        // Action
        BinnedSahHierarchy byDefault = new BinnedSahHierarchy();
        BinnedSahHierarchy explicitDefault = new BinnedSahHierarchy();
        byDefault.build(boxes);
        explicitDefault.build(boxes, BinnedSahHierarchy.DEFAULT_MAXIMUM_LEAF_SIZE);

        // Assert
        expectEq(byDefault.getNodeCount(), explicitDefault.getNodeCount());
    }
}
