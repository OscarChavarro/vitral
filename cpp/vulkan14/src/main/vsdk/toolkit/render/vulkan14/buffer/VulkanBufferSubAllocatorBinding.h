#ifndef __VULKAN_BUFFER_SUB_ALLOCATOR_BINDING__
#define __VULKAN_BUFFER_SUB_ALLOCATOR_BINDING__

#include <cstdint>
#include <vulkan/vulkan_core.h>

class VulkanBufferSubAllocatorBinding {
  public:
    VkBuffer buffer;
    uint64_t offset;
    uint64_t size;
    VkDeviceAddress address;
};

#endif
