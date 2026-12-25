#ifndef __VULKAN_TORUS_PACKER__
#define __VULKAN_TORUS_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/** `Torus` for `torus.glsl` */
class VulkanTorusPacker : public VulkanGeometryPacker {
  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
