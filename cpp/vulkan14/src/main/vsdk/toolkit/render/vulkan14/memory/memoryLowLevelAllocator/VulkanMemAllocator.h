#ifndef __VULKAN_MEM_ALLOCATOR__
#define __VULKAN_MEM_ALLOCATOR__

#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanMemHandle.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanMemHandleBase.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanBakedAllocateInfo.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanMemAllocateInfo.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanMemInfo.h"

class VulkanMemAllocator {
  public:

    virtual VulkanMemHandle allocMemory(
        const VulkanMemAllocateInfo &allocInfo, VkResult *pResult = nullptr) = 0;
    virtual void freeMemory(VulkanMemHandle memHandle) = 0;
    virtual VulkanMemInfo getMemoryInfo(VulkanMemHandle memHandle) const = 0;
    virtual void *map(VulkanMemHandle memHandle, VkDeviceSize offset = 0,
        VkDeviceSize size = VK_WHOLE_SIZE, VkResult *pResult = nullptr) = 0;
    virtual void unmap(VulkanMemHandle memHandle) = 0;
    virtual VkDevice getDevice() const = 0;
    virtual VkPhysicalDevice getPhysicalDevice() const = 0;
    virtual VkDeviceSize getMaximumAllocationSize() const;
    virtual ~VulkanMemAllocator() = default;
};

#endif
