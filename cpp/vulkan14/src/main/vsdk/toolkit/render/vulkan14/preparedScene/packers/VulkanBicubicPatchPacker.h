#ifndef __VULKAN_BICUBIC_PATCH_PACKER__
#define __VULKAN_BICUBIC_PATCH_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/** `ParametricBiCubicPatch` for `bicubicPatch.glsl` */
class VulkanBicubicPatchPacker : public VulkanGeometryPacker {
  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
