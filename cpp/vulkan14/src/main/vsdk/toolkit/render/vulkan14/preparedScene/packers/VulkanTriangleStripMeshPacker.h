#ifndef __VULKAN_TRIANGLE_STRIP_MESH_PACKER__
#define __VULKAN_TRIANGLE_STRIP_MESH_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/** `TriangleStripMesh`, as the triangles that it tests */
class VulkanTriangleStripMeshPacker : public VulkanGeometryPacker {
  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
