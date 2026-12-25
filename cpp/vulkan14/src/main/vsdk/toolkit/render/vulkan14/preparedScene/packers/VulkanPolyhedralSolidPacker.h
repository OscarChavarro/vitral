#ifndef __VULKAN_POLYHEDRAL_SOLID_PACKER__
#define __VULKAN_POLYHEDRAL_SOLID_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/**
`PolyhedralBoundedSolid` for `polygonMesh.glsl`: a polygon with holes for each
of its faces. Only its surface: the class does not classify rays.
*/
class VulkanPolyhedralSolidPacker : public VulkanGeometryPacker {
  private:
    bool hasTolerance;

  public:
    /**
    @param hasTolerance true to accept, as the class does, the points around
    the border of a face: next to an edge, they make some shadow on the other
    face. The shader always adds its own rounding, so there are no gaps
    between the faces without it.
    */
    explicit VulkanPolyhedralSolidPacker(bool hasTolerance = true);
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
