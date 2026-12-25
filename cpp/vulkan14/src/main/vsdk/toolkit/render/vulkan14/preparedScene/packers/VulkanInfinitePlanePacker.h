#ifndef __VULKAN_INFINITE_PLANE_PACKER__
#define __VULKAN_INFINITE_PLANE_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/** `InfinitePlane` and `PlanarHalfSpace` for `infinitePlane.glsl` */
class VulkanInfinitePlanePacker : public VulkanGeometryPacker {
  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
