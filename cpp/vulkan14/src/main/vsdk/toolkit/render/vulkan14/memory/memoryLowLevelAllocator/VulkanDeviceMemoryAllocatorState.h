#ifndef __VULKAN_DEVICE_MEMORY_ALLOCATOR_STATE__
#define __VULKAN_DEVICE_MEMORY_ALLOCATOR_STATE__

#include <cstdint>
#include <vulkan/vulkan_core.h>

class VulkanDeviceMemoryAllocatorState {
  public:
    VkMemoryAllocateFlags vkMemoryAllocateFlags = 0;
    uint32_t uint32TAllocateDeviceMask = 0;
};

#endif
