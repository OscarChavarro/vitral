#ifndef __VULKAN_BAKED_ALLOCATE_INFO__
#define __VULKAN_BAKED_ALLOCATE_INFO__

#include <vulkan/vulkan_core.h>

class VulkanBakedAllocateInfo {
  public:
    VulkanBakedAllocateInfo() = default;

    VulkanBakedAllocateInfo(VulkanBakedAllocateInfo &&other) = delete;
    VulkanBakedAllocateInfo operator=(VulkanBakedAllocateInfo &&other) = delete;
    VulkanBakedAllocateInfo(const VulkanBakedAllocateInfo &) = delete;
    VulkanBakedAllocateInfo operator=(const VulkanBakedAllocateInfo) = delete;

    VkMemoryAllocateInfo memAllocInfo{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    VkMemoryAllocateFlagsInfo flagsInfo{
        VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO};
    VkMemoryDedicatedAllocateInfo dedicatedInfo{
        VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO};
};

#endif
