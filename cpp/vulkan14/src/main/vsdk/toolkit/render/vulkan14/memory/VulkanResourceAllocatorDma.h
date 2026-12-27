#ifndef __VULKAN_RESOURCE_ALLOCATOR_DMA__
#define __VULKAN_RESOURCE_ALLOCATOR_DMA__

#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanDeviceMemoryAllocator.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"

class VulkanResourceAllocatorDma : public VulkanResourceAllocator {
  public:
    VulkanResourceAllocatorDma() = default;
    virtual ~VulkanResourceAllocatorDma();

    void init(VkDevice device, VkPhysicalDevice physicalDevice,
        VkDeviceSize stagingBlockSize = VULKAN14_DEFAULT_STAGING_BLOCKSIZE,
        VkDeviceSize memBlockSize = 0);

    void deinit();

    /** The memory of the device that the resources hold */
    const VulkanDeviceMemoryUsage &getUsage() const;

  protected:
    VulkanDeviceMemoryAllocator *deviceMemoryAllocator = nullptr;
};

#endif
