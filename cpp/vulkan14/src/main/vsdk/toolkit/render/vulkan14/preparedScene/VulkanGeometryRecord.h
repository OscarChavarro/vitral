#ifndef __VULKAN_GEOMETRY_RECORD__
#define __VULKAN_GEOMETRY_RECORD__

#include <cstdint>

/** `GeometryRecord` of `geometryTables.glsl` */
class VulkanGeometryRecord {
  public:
    int32_t type;
    int32_t number;
    int32_t integer;
    int32_t node;
};

#endif
