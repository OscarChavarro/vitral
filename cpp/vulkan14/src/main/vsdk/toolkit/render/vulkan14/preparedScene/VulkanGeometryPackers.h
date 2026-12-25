#ifndef __VULKAN_GEOMETRY_PACKERS__
#define __VULKAN_GEOMETRY_PACKERS__

class Geometry;
class VulkanGeometryTables;

/** The packers of all the geometry modules */
class VulkanGeometryPackers {
  public:
    /**
    Writes a geometry with the first packer that accepts it.
    @return the index of its record, or -1 when no module traces it
    */
    static int pack(const Geometry &geometry, VulkanGeometryTables &tables);
};

#endif
