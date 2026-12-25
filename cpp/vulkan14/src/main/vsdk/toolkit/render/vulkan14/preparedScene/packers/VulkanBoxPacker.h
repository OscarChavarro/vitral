#ifndef __VULKAN_BOX_PACKER__
#define __VULKAN_BOX_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/** `Box` for `box.glsl` */
class VulkanBoxPacker : public VulkanGeometryPacker {
  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
