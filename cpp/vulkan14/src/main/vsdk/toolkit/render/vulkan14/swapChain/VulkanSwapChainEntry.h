#ifndef __VULKAN_SWAP_CHAIN_ENTRY__
#define __VULKAN_SWAP_CHAIN_ENTRY__

#include <vulkan/vulkan_core.h>

class VulkanSwapChainEntry {
  public:
    VkImage image{};
    VkImageView imageView{};
};

#endif
