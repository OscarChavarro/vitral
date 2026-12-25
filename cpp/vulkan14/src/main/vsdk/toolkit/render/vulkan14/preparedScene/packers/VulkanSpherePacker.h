#ifndef __VULKAN_SPHERE_PACKER__
#define __VULKAN_SPHERE_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/** `Sphere` for `sphere.glsl` */
class VulkanSpherePacker : public VulkanGeometryPacker {
  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
