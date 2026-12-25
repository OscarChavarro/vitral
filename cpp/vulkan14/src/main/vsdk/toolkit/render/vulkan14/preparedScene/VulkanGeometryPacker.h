#ifndef __VULKAN_GEOMETRY_PACKER__
#define __VULKAN_GEOMETRY_PACKER__

class Geometry;
class VulkanGeometryTables;

/**
Writes one kind of geometry to the tables of its GLSL module, in the layout
that the comment at the top of the module gives.
*/
class VulkanGeometryPacker {
  public:
    virtual ~VulkanGeometryPacker() {}
    /**
    @return false when the geometry is not of the kind of this packer, or it
    has something its module cannot trace; records left behind are removed by
    the caller
    */
    virtual bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const = 0;
};

#endif
