#ifndef __VULKAN_FUNCTIONAL_EXPLICIT_SURFACE_PACKER__
#define __VULKAN_FUNCTIONAL_EXPLICIT_SURFACE_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/**
`FunctionalExplicitSurface` for `triangleMesh.glsl`: the CPU traces its
tessellation too, never the function.
*/
class VulkanFunctionalExplicitSurfacePacker : public VulkanGeometryPacker {
  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
