#ifndef __VULKAN_DEVICE_MEMORY_ALLOCATOR_BLOCK_ID__
#define __VULKAN_DEVICE_MEMORY_ALLOCATOR_BLOCK_ID__

#include <cstdint>
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanAllocationID.h"

class VulkanDeviceMemoryAllocatorBlockID {
  public:
    uint32_t index = VulkanAllocationID::INVALID_INDEX;
    uint32_t generation = 0;

    bool
    isEqual(const VulkanDeviceMemoryAllocatorBlockID &other) const
    {
        return index == other.index && generation == other.generation;
    }
    uint32_t
    instantiate(uint32_t newIndex)
    {
        uint32_t oldIndex = index;
        index = newIndex;
        generation++;
        return oldIndex;
    }

    friend bool
    operator==(const VulkanDeviceMemoryAllocatorBlockID &lhs,
        const VulkanDeviceMemoryAllocatorBlockID &rhs)
    {
        return rhs.isEqual(lhs);
    }
};

#endif
