#ifndef __VULKAN_QUADRIC_SURFACE_PACKER__
#define __VULKAN_QUADRIC_SURFACE_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

class QuadricSurface;
class Vector3Dd;

/** `QuadricSurface` for `quadricSurface.glsl` */
class VulkanQuadricSurfacePacker : public VulkanGeometryPacker {
  private:
    static Vector3Dd findCenter(const QuadricSurface &quadric);

  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
