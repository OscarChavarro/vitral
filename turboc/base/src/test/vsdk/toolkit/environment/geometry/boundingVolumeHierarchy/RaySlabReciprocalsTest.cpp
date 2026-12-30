#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/RaySlabReciprocals.h"

TEST(RaySlabReciprocalsTest, DegenerateComponentsUseTheOriginTest) {
    // 1. Arrange
    const Vector3Dd mixedDirection(2.0, 5e-13, -4.0);
    const Vector3Dd edgeDirection(1e-12, -1e-12, 0.0);

    // Action
    RaySlabReciprocals r(mixedDirection);
    RaySlabReciprocals edge(edgeDirection);

    // Assert
    EXPECT_DOUBLE_EQ(0.5, r.getInverseX());
    EXPECT_FALSE(r.isDegenerateX());
    EXPECT_TRUE(r.isDegenerateY());
    EXPECT_EQ(0.0, r.getInverseY());
    EXPECT_DOUBLE_EQ(-0.25, r.getInverseZ());
    EXPECT_FALSE(r.isDegenerateZ());
    EXPECT_FALSE(edge.isDegenerateX());
    EXPECT_FALSE(edge.isDegenerateY());
    EXPECT_TRUE(edge.isDegenerateZ());
}

VITRAL_TEST_MAIN()
