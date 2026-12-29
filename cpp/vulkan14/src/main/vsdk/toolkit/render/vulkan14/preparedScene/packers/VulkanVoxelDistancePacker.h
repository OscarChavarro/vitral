#ifndef __VULKAN_VOXEL_DISTANCE_PACKER__
#define __VULKAN_VOXEL_DISTANCE_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

class VoxelDistanceField;

/**
The samples of the `VoxelDistanceField` of a `VoxelVolume`, for
`voxelDistance.glsl`, and the list of the cells that have surface
*/
class VulkanVoxelDistancePacker : public VulkanGeometryPacker {
  private:
    static void addCells(const VoxelDistanceField &field, VulkanGeometryTables &tables);

  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
