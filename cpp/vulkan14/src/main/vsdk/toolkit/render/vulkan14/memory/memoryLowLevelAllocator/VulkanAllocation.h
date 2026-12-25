#ifndef __VULKAN_ALLOCATION__
#define __VULKAN_ALLOCATION__

#include <vulkan/vulkan_core.h>

class VulkanAllocation {
  public:
    VkDeviceMemory vkDeviceMemory = VK_NULL_HANDLE;
    VkDeviceSize vkDeviceSizeOffset = 0;
    VkDeviceSize vkDeviceSizeSize = 0;
};

#endif
