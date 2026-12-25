#ifndef __VULKAN_ACCEL_KHRRESOURCE__
#define __VULKAN_ACCEL_KHRRESOURCE__

#include <vulkan/vulkan_core.h>
#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"

class VulkanAccelKHRResource {
  public:
    VkAccelerationStructureKHR accel = VK_NULL_HANDLE;
    VulkanBufferResource buffer;
    VkDeviceAddress address{0};
};

#endif
