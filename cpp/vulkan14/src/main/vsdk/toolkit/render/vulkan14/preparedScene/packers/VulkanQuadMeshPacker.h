#ifndef __VULKAN_QUAD_MESH_PACKER__
#define __VULKAN_QUAD_MESH_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/** `QuadMesh`, that the CPU traces as a group of triangle meshes */
class VulkanQuadMeshPacker : public VulkanGeometryPacker {
  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
