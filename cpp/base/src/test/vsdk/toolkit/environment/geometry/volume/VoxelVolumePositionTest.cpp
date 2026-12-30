#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

// Relation between the voxels and the points of the cube from -1 to 1.
TEST(VoxelVolumePositionTest, AnyPointOfAVoxelHasItsIndices) {
    const double fractions[] = {0.01, 0.25, 0.5, 0.75, 0.99};
    // 1. Arrange
    VoxelVolume volume;
    volume.init(7, 5, 3);

    for ( int f = 0; f < 5; f++ ) {
        for ( int i = 0; i < 3; i++ ) {
            // Action
            const int x = volume.getNearestIFromX(2*(i + 4 + fractions[f])/7 - 1);
            const int y = volume.getNearestJFromY(2*(i + 2 + fractions[f])/5 - 1);
            const int z = volume.getNearestKFromZ(2*(i + fractions[f])/3 - 1);

            // Assert
            EXPECT_EQ(i + 4, x);
            EXPECT_EQ(i + 2, y);
            EXPECT_EQ(i, z);
        }
    }
}

TEST(VoxelVolumePositionTest, TheCenterOfAVoxelReadsAndWritesThatVoxel) {
    // 1. Arrange
    VoxelVolume volume;
    volume.init(11, 13, 9);

    for ( int i = 0; i < 11; i++ ) {
        for ( int j = 0; j < 13; j++ ) {
            for ( int k = 0; k < 9; k++ ) {
                const Vector3Dd center = volume.getVoxelPosition(i, j, k);
                const int value = 1 + (i + 11*(j + 13*k)) % 255;

                // Action
                volume.putVoxelAtPosition(center, (char)value);

                // Assert
                EXPECT_EQ(value, volume.getVoxel(i, j, k));
                EXPECT_EQ(value, volume.getVoxelAtPosition(center));
            }
        }
    }
}

TEST(VoxelVolumePositionTest, TheEndsOfTheCubeBelongToItsFirstAndLastVoxels) {
    // 1. Arrange
    VoxelVolume volume;
    volume.init(4, 4, 4);
    volume.putVoxel(0, 0, 0, (char)10);
    volume.putVoxel(3, 3, 3, (char)20);

    // Action
    const int first = volume.getVoxelAtPosition(-1, -1, -1);
    const int last = volume.getVoxelAtPosition(Vector3Dd(1, 1, 1));
    const int outside = volume.getVoxelAtPosition(Vector3Dd(1.001, 1, 1));

    // Assert
    EXPECT_EQ(10, first);
    EXPECT_EQ(20, last);
    EXPECT_EQ(0, outside);
}

// The following cases have the names of those of Java's
// VoxelVolumePositionTest.
TEST(VoxelVolumePositionTest, given_theEndsOfTheCube_when_read_then_belongToTheFirstAndLastVoxels) {
    // 1. Arrange
    VoxelVolume volume;
    volume.init(4, 4, 4);
    volume.putVoxel(0, 0, 0, (char)10);
    volume.putVoxel(3, 3, 3, (char)20);

    // Action
    volume.putVoxelAtPosition(-1.001, -1, -1, (char)30);
    volume.putVoxelAtPosition(Vector3Dd(1, 1.001, 1), (char)30);

    // Assert
    EXPECT_EQ(0, volume.getVoxelAtPosition(0, 0, -1.001));
    EXPECT_EQ(10, volume.getVoxel(0, 0, 0));
    EXPECT_EQ(20, volume.getVoxel(3, 3, 3));
}

TEST(VoxelVolumePositionTest, given_indicesOutsideTheVolume_when_used_then_theyAreIgnored) {
    // 1. Arrange
    VoxelVolume volume;
    volume.init(2, 2, 2);

    // Action
    volume.putVoxel(2, 0, 0, (char)-1);
    volume.putVoxel(0, -1, 0, (char)-1);
    volume.putVoxel(0, 0, 2, (char)-1);

    // Assert
    EXPECT_FALSE(volume.isFilled(2, 0, 0));
    EXPECT_FALSE(volume.isFilled(0, -1, 0));
    EXPECT_FALSE(volume.isFilled(0, 0, 2));
    EXPECT_EQ(0.0, volume.doCenterOfMass().length());
}

TEST(VoxelVolumePositionTest, given_twoVoxels_when_theCenterOfMassIsCalculated_then_isWeightedByTheirValues) {
    // 1. Arrange
    VoxelVolume volume;
    volume.init(4, 4, 4);
    volume.putVoxel(0, 0, 0, (char)50);
    volume.putVoxel(3, 0, 0, (char)150);

    // Action
    const Vector3Dd center = volume.doCenterOfMass();

    // Assert
    // x = (-0.75*50 + 0.75*150) / 200
    EXPECT_LT(center.subtract(Vector3Dd(0.375, -0.75, -0.75)).length(), 1e-12);
}

TEST(VoxelVolumePositionTest, given_aBox_when_itsTransformIsAsked_then_theCubeIsCenteredAroundTheBox) {
    // 1. Arrange
    const double minMax[6] = {1, 2, 3, 5, 4, 4};

    // Action
    const Matrix4x4d transform = VoxelVolume::getTransformFromVoxelFrameToMinMax(minMax);
    const Vector3Dd center = transform.multiply(Vector3Dd(0, 0, 0));
    const Vector3Dd corner = transform.multiply(Vector3Dd(1, 1, 1));

    // Assert
    EXPECT_LT(center.subtract(Vector3Dd(3, 3, 3.5)).length(), 1e-12);
    EXPECT_LT(corner.subtract(Vector3Dd(5, 5, 5.5)).length(), 1e-12);
    EXPECT_NEAR(2, corner.x() - center.x(), 1e-12);
}
