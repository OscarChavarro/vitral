#ifndef __VULKAN_SWAP_CHAIN_SEMAPHORE_ENTRY__
#define __VULKAN_SWAP_CHAIN_SEMAPHORE_ENTRY__

#include <vulkan/vulkan_core.h>

class VulkanSwapChainSemaphoreEntry {
  public:
    VkSemaphore readSemaphore{};
    VkSemaphore writtenSemaphore{};
};

#endif
