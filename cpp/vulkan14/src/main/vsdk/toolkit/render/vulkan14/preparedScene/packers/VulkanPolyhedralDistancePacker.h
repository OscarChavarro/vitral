#ifndef __VULKAN_POLYHEDRAL_DISTANCE_PACKER__
#define __VULKAN_POLYHEDRAL_DISTANCE_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/**
The `PolyhedralDistanceField` of a `PolyhedralBoundedSolid`, for
`polyhedralDistance.glsl`
*/
class VulkanPolyhedralDistancePacker : public VulkanGeometryPacker {
  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
