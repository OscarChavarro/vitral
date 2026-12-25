#include <cmath>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "support/GeometryDifference.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"

/** A thick shell with loose voxels around it, or every voxel */
static VoxelVolume *
createVolume(int xSize, int ySize, int zSize, bool isFull)
{
    VoxelVolume *volume = new VoxelVolume();
    volume->init(xSize, ySize, zSize);
    for (int z = 0; z < zSize; z++) {
        for (int y = 0; y < ySize; y++) {
            for (int x = 0; x < xSize; x++) {
                const double r = volume->getVoxelPosition(x, y, z).length();
                const bool isLoose = (7 * x + 13 * y + 29 * z) % 101 == 0;
                const bool isFilled = isFull || (r > 0.55 && r < 0.75) || isLoose;
                volume->putVoxel(x, y, z, static_cast<char>(isFilled ? 200 : 90));
            }
        }
    }
    return volume;
}

TEST(VulkanVoxelVolumeTest, SmallVolumes)
{
    GeometryDifference::check(
        "One voxel", createVolume(1, 1, 1, true), GeometryDifference::SURFACE);
    GeometryDifference::check(
        "Volume of 7 x 3 x 5", createVolume(7, 3, 5, false), GeometryDifference::SURFACE);
    GeometryDifference::check(
        "Volume of 1 x 2 x 40", createVolume(1, 2, 40, false), GeometryDifference::SURFACE);
}

TEST(VulkanVoxelVolumeTest, LargeVolume)
{
    GeometryDifference::check(
        "Volume of 70 x 64 x 50", createVolume(70, 64, 50, false), GeometryDifference::SURFACE);
}
