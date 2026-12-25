#ifndef __VULKAN_CONTEXT_QUEUE_SCORE__
#define __VULKAN_CONTEXT_QUEUE_SCORE__

#include <cstdint>

class VulkanContextQueueScore {
  public:
    uint32_t score = 0;
    uint32_t familyIndex = ~0U;
    uint32_t queueIndex = ~0U;
};

#endif
