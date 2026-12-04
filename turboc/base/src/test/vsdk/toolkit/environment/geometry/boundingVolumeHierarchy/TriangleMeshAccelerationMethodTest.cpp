#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.h"

TEST(TriangleMeshAccelerationMethodTest, NamesRoundTrip) {
    // Action / Assert
    for (int code = 0; code < TriangleMeshAccelerationMethodUtil::COUNT; code++) {
        const TriangleMeshAccelerationMethod::Value method =
            TriangleMeshAccelerationMethodUtil::fromCode(code);
        TriangleMeshAccelerationMethod::Value parsed = TriangleMeshAccelerationMethod::BRUTE_FORCE;
        EXPECT_TRUE(TriangleMeshAccelerationMethodUtil::fromName(
            TriangleMeshAccelerationMethodUtil::name(method), parsed));
        EXPECT_TRUE(parsed == method);
    }
}

TEST(TriangleMeshAccelerationMethodTest, UnknownNamesAreRejectedAndVoxelBuildsTheGrid) {
    // 1. Arrange
    TriangleMeshAccelerationMethod::Value unused = TriangleMeshAccelerationMethod::BRUTE_FORCE;
    TriangleMeshAccelerationMethod::Value voxel = TriangleMeshAccelerationMethod::BRUTE_FORCE;

    // Action
    const BOOLEAN octreeParsed = TriangleMeshAccelerationMethodUtil::fromName("octree", unused);
    const TriangleAccelerationStructure *bruteForce = TriangleAccelerationStructure::create(
        TriangleMeshAccelerationMethod::BRUTE_FORCE);
    const BOOLEAN voxelParsed = TriangleMeshAccelerationMethodUtil::fromName("voxel", voxel);
    TriangleAccelerationStructure *grid = TriangleAccelerationStructure::create(voxel);

    // Assert
    EXPECT_FALSE(octreeParsed);
    EXPECT_TRUE(bruteForce == 0);
    EXPECT_TRUE(voxelParsed);
    ASSERT_TRUE(grid != 0);
    EXPECT_TRUE(grid->getMethod() == TriangleMeshAccelerationMethod::VOXEL_GRID);
    delete grid;
}

VITRAL_TEST_MAIN()
