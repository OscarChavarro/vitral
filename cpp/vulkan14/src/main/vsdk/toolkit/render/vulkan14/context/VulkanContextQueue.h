#ifndef __VULKAN_CONTEXT_QUEUE__
#define __VULKAN_CONTEXT_QUEUE__

#include <cstdint>
#include <vulkan/vulkan_core.h>

class VulkanContextQueue {
  public:
    VkQueue queue = VK_NULL_HANDLE;
    uint32_t familyIndex = ~0U;
    uint32_t queueIndex = ~0U;

    operator VkQueue() const { return queue; }
    operator uint32_t() const { return familyIndex; }
};

#endif
