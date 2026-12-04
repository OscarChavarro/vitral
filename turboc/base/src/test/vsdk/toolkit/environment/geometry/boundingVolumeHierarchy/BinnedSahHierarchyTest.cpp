#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationTestData.h"

// Leaf size parameter: leaves never exceed twice the requested size (they
// may keep up to that when a split is not cheaper), and size 1 gives one
// primitive per leaf on boxes that never share a centroid.
TEST(BinnedSahHierarchyTest, MaximumLeafSizeIsHonored) {
    // 1. Arrange
    ArrayList<double> boxes;
    TriangleAccelerationTestRandom random(5);
    long int i;
    for (i = 0; i < 500; i++) {
        const double x = random.next() * 10, y = random.next() * 10, z = random.next() * 10;
        boxes.add(x);
        boxes.add(y);
        boxes.add(z);
        boxes.add(x + 0.1);
        boxes.add(y + 0.1);
        boxes.add(z + 0.1);
    }

    // Action / Assert
    for (int leafSize = 1; leafSize <= 8; leafSize *= 2) {
        BinnedSahHierarchy hierarchy;
        hierarchy.build(boxes, leafSize);
        int largest = 0;
        for (i = 0; i < hierarchy.getNodeCount(); i++) {
            if (hierarchy.getCount((int)i) > largest) largest = hierarchy.getCount((int)i);
        }
        EXPECT_LE(largest, 2 * leafSize);
        if (leafSize == 1) {
            EXPECT_EQ(1, largest);
            EXPECT_EQ(2L * 500 - 1, hierarchy.getNodeCount());
        }
    }

    // Action
    BinnedSahHierarchy byDefault;
    BinnedSahHierarchy explicitDefault;
    byDefault.build(boxes);
    explicitDefault.build(boxes, BinnedSahHierarchy::DEFAULT_MAXIMUM_LEAF_SIZE);

    // Assert
    EXPECT_EQ(byDefault.getNodeCount(), explicitDefault.getNodeCount());
}

VITRAL_TEST_MAIN()
