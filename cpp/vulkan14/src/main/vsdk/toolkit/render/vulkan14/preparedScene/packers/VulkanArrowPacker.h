#ifndef __VULKAN_ARROW_PACKER__
#define __VULKAN_ARROW_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/** `Arrow` for `arrow.glsl` */
class VulkanArrowPacker : public VulkanGeometryPacker {
  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
