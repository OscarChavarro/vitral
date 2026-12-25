#ifndef __VULKAN_BODY_RECORD__
#define __VULKAN_BODY_RECORD__

#include <cstdint>

/** `BodyRecord` of `geometryTables.glsl` */
class VulkanBodyRecord {
  public:
    int32_t geometry;
    int32_t csg;
    int32_t placement;
    int32_t appearance;
};

#endif
