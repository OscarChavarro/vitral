#ifndef __VULKAN_POLYGON_2D_PACKER__
#define __VULKAN_POLYGON_2D_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/** `Polygon2D`, on the plane z = 0, as one face of `polygonMesh.glsl` */
class VulkanPolygon2DPacker : public VulkanGeometryPacker {
  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
