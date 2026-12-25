#ifndef __VULKAN_MEM_INFO__
#define __VULKAN_MEM_INFO__

#include <vulkan/vulkan_core.h>

class VulkanMemInfo {
  public:
    VkDeviceMemory memory;
    VkDeviceSize offset;
    VkDeviceSize size;
};

#endif
