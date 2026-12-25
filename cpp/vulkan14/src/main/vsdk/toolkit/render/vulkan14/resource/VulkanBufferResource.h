#ifndef __VULKAN_BUFFER_RESOURCE__
#define __VULKAN_BUFFER_RESOURCE__

#include <vulkan/vulkan_core.h>
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanMemAllocator.h"

class VulkanBufferResource {
  public:
    VkBuffer buffer = VK_NULL_HANDLE;
    VulkanMemHandle memHandle{};
    VkDeviceAddress address{0};
};

#endif
