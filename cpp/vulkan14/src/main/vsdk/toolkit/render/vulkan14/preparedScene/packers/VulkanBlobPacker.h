#ifndef __VULKAN_BLOB_PACKER__
#define __VULKAN_BLOB_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

/** `BlobSolid` for `blob.glsl` */
class VulkanBlobPacker : public VulkanGeometryPacker {
  private:
    // Up to this number a loop over the components costs less than a hierarchy
    static const int MAXIMUM_COMPONENTS_WITHOUT_HIERARCHY = 8;

  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
