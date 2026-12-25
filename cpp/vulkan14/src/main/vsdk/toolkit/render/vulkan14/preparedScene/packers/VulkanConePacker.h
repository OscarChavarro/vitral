#ifndef __VULKAN_CONE_PACKER__
#define __VULKAN_CONE_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/** `Cone` for `cone.glsl` */
class VulkanConePacker : public VulkanGeometryPacker {
  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
    /** Appends the four numbers that `cone.glsl` reads for a cone */
    static void addShape(
        double bottomRadius, double topRadius, double height, VulkanGeometryTables &tables);
};

#endif
