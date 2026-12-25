#ifndef __VULKAN_RANGE_ALLOCATOR_RANGE__
#define __VULKAN_RANGE_ALLOCATOR_RANGE__

#include <cstdint>

class VulkanRangeAllocatorRange {
  public:
    uint32_t first;
    uint32_t last;
};

#endif
