#ifndef __VULKAN_STAGING_MEMORY_SET_ID__
#define __VULKAN_STAGING_MEMORY_SET_ID__

#include <cstdint>

class VulkanStagingMemorySetID {
  private:
    uint32_t index = ~0U;

    friend class VulkanStagingMemoryManager;
};

#endif
