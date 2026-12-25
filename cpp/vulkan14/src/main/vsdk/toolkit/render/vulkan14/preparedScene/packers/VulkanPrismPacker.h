#ifndef __VULKAN_PRISM_PACKER__
#define __VULKAN_PRISM_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/** `Prism` for `prism.glsl` */
class VulkanPrismPacker : public VulkanGeometryPacker {
  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
