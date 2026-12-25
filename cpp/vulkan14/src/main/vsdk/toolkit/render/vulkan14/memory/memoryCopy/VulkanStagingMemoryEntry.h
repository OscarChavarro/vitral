#ifndef __VULKAN_STAGING_MEMORY_ENTRY__
#define __VULKAN_STAGING_MEMORY_ENTRY__

#include "vsdk/toolkit/render/vulkan14/buffer/VulkanBufferSubAllocator.h"

class VulkanStagingMemoryEntry {
  public:
    VulkanBufferSubAllocatorHandle bufferSubAllocatorHandle;
    bool boolToDevice;
};

#endif
