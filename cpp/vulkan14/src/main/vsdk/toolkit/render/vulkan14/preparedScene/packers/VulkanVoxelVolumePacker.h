#ifndef __VULKAN_VOXEL_VOLUME_PACKER__
#define __VULKAN_VOXEL_VOLUME_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/** `VoxelVolume` for `voxelVolume.glsl` */
class VulkanVoxelVolumePacker : public VulkanGeometryPacker {
  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
