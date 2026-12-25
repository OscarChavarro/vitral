#ifndef __VULKAN_IMAGE_RESOURCE__
#define __VULKAN_IMAGE_RESOURCE__

#include <vulkan/vulkan_core.h>
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanMemAllocator.h"

class VulkanImageResource {
  public:
    VkImage image = VK_NULL_HANDLE;
    VulkanMemHandle memHandle{nullptr};
};

#endif
