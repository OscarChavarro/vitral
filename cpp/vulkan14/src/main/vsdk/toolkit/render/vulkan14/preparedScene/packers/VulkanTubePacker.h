#ifndef __VULKAN_TUBE_PACKER__
#define __VULKAN_TUBE_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/** `Tube` for `tube.glsl` */
class VulkanTubePacker : public VulkanGeometryPacker {
  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
