#ifndef __VULKAN_DEVICE_MEMORY_ALLOCATOR_BLOCK__
#define __VULKAN_DEVICE_MEMORY_ALLOCATOR_BLOCK__

#include <cstdint>
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanDeviceMemoryAllocatorBlockID.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanRangeAllocator.h"

class VulkanDeviceMemoryAllocatorBlock {
  public:
    VulkanDeviceMemoryAllocatorBlockID id{};
    VkDeviceMemory mem = VK_NULL_HANDLE;
    VulkanRangeAllocator<256> rangeAllocator256;

    VkDeviceSize vkDeviceSizeAllocationSize = 0;
    VkDeviceSize vkDeviceSizeUsedSize = 0;

    bool boolIsLinear = false;
    bool boolIsDedicated = false;
    bool boolIsFirst = false;
    VkMemoryAllocateFlags vkMemoryAllocateFlags{};
    uint32_t uint32TAllocateDeviceMask = 0;

    uint32_t uint32TMemoryTypeIndex = 0;
    uint32_t uint32TAllocationCount = 0;
    uint32_t uint32TMapCount = 0;
    uint32_t uint32TMappable = 0;
    uint8_t *uint8TPMapped = nullptr;

    VulkanDeviceMemoryAllocatorBlock &operator=(
        VulkanDeviceMemoryAllocatorBlock &&) = default;
    VulkanDeviceMemoryAllocatorBlock &operator=(
        const VulkanDeviceMemoryAllocatorBlock &) = default;
    VulkanDeviceMemoryAllocatorBlock(VulkanDeviceMemoryAllocatorBlock &&) = default;
    VulkanDeviceMemoryAllocatorBlock(const VulkanDeviceMemoryAllocatorBlock &) = default;
    VulkanDeviceMemoryAllocatorBlock() = default;
};

#endif
