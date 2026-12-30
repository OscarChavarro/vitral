#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBoundingVolume.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BoundingVolumeHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/PreRayHitElement.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

TEST(AabbBoundingVolumeTest, FiltersAreConservativeAndCopiesAreIndependent) {
    // 1. Arrange
    AabbBoundingVolume volume(Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1));
    const PreRayHitElement &filter = volume;
    Ray hit(Vector3Dd(-5, 0, 0), Vector3Dd(1, 0, 0));
    Ray miss(Vector3Dd(-5, 3, 0), Vector3Dd(1, 0, 0));

    // Action
    BoundingVolumeHierarchy *copy = volume.copy();
    const BOOLEAN hitMayIntersect = filter.mayIntersect(hit);
    const BOOLEAN missMayIntersect = filter.mayIntersect(miss);
    const BOOLEAN reachedBefore4 = filter.mayIntersectBefore(hit, 4.0);
    const BOOLEAN reachedBefore3 = filter.mayIntersectBefore(hit, 3.0);
    const BOOLEAN centerContained = volume.containsPoint(Vector3Dd(0, 0, 0), 0.0);

    // Assert
    EXPECT_TRUE(hitMayIntersect);
    EXPECT_FALSE(missMayIntersect);
    EXPECT_TRUE(reachedBefore4);
    EXPECT_FALSE(reachedBefore3);
    EXPECT_TRUE(centerContained);
    EXPECT_EQ(Vector3Dd(1, 1, 1), copy->axisAlignedExtent().getMax());
    EXPECT_FALSE(copy->isUnbounded());
    delete copy;
    EXPECT_TRUE(AabbBoundingVolume().isUnbounded());
}

VITRAL_TEST_MAIN()
