#ifndef __VULKAN_TEXTURE_RESOURCE__
#define __VULKAN_TEXTURE_RESOURCE__

#include <vulkan/vulkan_core.h>
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanMemAllocator.h"

class VulkanTextureResource {
  public:
    VkImage image = VK_NULL_HANDLE;
    VulkanMemHandle memHandle{nullptr};
    VkDescriptorImageInfo descriptor{};
};

#endif
