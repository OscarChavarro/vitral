#ifndef __VULKAN_SAMPLER_POOL_ENTRY__
#define __VULKAN_SAMPLER_POOL_ENTRY__

#include <cstdint>
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/samplers/VulkanSamplerState.h"

class VulkanSamplerPoolEntry {
  public:
    VkSampler sampler = nullptr;
    uint32_t nextFreeIndex = ~0U;
    uint32_t refCount = 0;
    VulkanSamplerState state;
};

#endif
