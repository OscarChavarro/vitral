#ifndef __VULKAN_DEVICE_MEMORY_ALLOCATION_INFO__
#define __VULKAN_DEVICE_MEMORY_ALLOCATION_INFO__

#include <cstdint>

#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanAllocationID.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanDeviceMemoryAllocatorBlockID.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanAllocation.h"

class VulkanDeviceMemoryAllocationInfo {
  public:
    VulkanAllocationID allocationID{};
    VulkanAllocation allocationData{};
    uint32_t uint32TBlockOffset = 0;
    uint32_t uint32TBlockSize = 0;
    VulkanDeviceMemoryAllocatorBlockID deviceMemoryAllocatorBlockID{};
};

#endif
