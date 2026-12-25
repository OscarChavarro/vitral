#ifndef __VULKAN_POLYGON_MESH_PACKER__
#define __VULKAN_POLYGON_MESH_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/**
`PolygonMesh`, and `ElevationGridSurface` and `ExtrusionSurface`, that are
traced as one: triangles when all the faces are, or else `polygonMesh.glsl`
*/
class VulkanPolygonMeshPacker : public VulkanGeometryPacker {
  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
