#ifndef __VULKAN_SAMPLER_POOL__
#define __VULKAN_SAMPLER_POOL__

#include <vulkan/vulkan_core.h>
#include "vsdk/toolkit/render/vulkan14/samplers/VulkanSamplerPoolEntry.h"
#include "vsdk/toolkit/render/vulkan14/samplers/VulkanSamplerState.h"

#include <cstdint>
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "java/util/concurrent/locks/ReentrantLock.h"


class VulkanSamplerPool {
  public:
    VulkanSamplerPool(VulkanSamplerPool const &) = delete;
    VulkanSamplerPool &operator=(VulkanSamplerPool const &) = delete;

    VulkanSamplerPool();
    ~VulkanSamplerPool();

    void
    init(VkDevice device)
    {
        vkDevice = device;
    }
    void deinit();

    VkSampler acquireSampler(const VkSamplerCreateInfo &createInfo);

    void releaseSampler(VkSampler sampler);

  private:

    java::ReentrantLock lockSamplerPool;
    VkDevice vkDevice = nullptr;
    uint32_t uint32TFreeIndex = ~0;
    java::ArrayList<VulkanSamplerPoolEntry> vectorSamplerPoolEntry;

    java::HashMap<VulkanSamplerState, uint32_t> unorderedMapSamplerStateToUint32T;
    java::HashMap<VkSampler, uint32_t> unorderedMapVkSamplerToUint32T;
};

#endif
