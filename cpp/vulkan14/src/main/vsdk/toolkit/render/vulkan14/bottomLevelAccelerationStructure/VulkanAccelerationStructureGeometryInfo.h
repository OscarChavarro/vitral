#ifndef __VULKAN_ACCELERATION_STRUCTURE_GEOMETRY_INFO__
#define __VULKAN_ACCELERATION_STRUCTURE_GEOMETRY_INFO__

#include <vulkan/vulkan_core.h>

class VulkanAccelerationStructureGeometryInfo {
  public:
    VkAccelerationStructureGeometryKHR vkAccelerationStructureGeometryKHR{
        VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
    VkAccelerationStructureBuildRangeInfoKHR
        vkAccelerationStructureBuildRangeInfoKHR{};
};

#endif
