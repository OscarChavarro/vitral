#ifndef __VULKAN_STAGING_SET__
#define __VULKAN_STAGING_SET__

#include <cstdint>
#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/memory/memoryCopy/VulkanStagingMemoryEntry.h"

class VulkanStagingSet {
  public:
    uint32_t uint32TIndex = ~0U;
    VkFence vkFence = VK_NULL_HANDLE;
    bool boolManualSet = false;
    java::ArrayList<VulkanStagingMemoryEntry> vectorStagingMemoryEntry;
};

#endif
