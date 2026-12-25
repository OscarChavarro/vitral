#ifndef __VULKAN_BUFFER_SUB_ALLOCATOR_BLOCK__
#define __VULKAN_BUFFER_SUB_ALLOCATOR_BLOCK__

#include <cstdint>
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanRangeAllocator.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanMemAllocator.h"

class VulkanBufferSubAllocatorBlock {
  public:
    uint32_t index = ~0U;
    VkDeviceSize size = 0;
    VkBuffer buffer = VK_NULL_HANDLE;
    VulkanRangeAllocator<16> range;
    VulkanMemHandle memory = nullptr;
    uint8_t *mapping = nullptr;
    VkDeviceAddress address = 0;
    bool isDedicated = false;
};

#endif
