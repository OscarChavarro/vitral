#ifndef __VULKAN_HEIGHT_FIELD_PACKER__
#define __VULKAN_HEIGHT_FIELD_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/** `HeightFieldSolid` for `heightField.glsl` */
class VulkanHeightFieldPacker : public VulkanGeometryPacker {
  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
