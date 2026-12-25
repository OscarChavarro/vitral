#ifndef __VULKAN_MEM_ALLOCATOR_DMA__
#define __VULKAN_MEM_ALLOCATOR_DMA__

#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanMemAllocator.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanDeviceMemoryAllocator.h"

class VulkanMemAllocatorDma : public VulkanMemAllocator {
  public:
    VulkanMemAllocatorDma() = default;
    explicit VulkanMemAllocatorDma(VulkanDeviceMemoryAllocator *dma) { init(dma); }
    virtual ~VulkanMemAllocatorDma() { deinit(); }

    bool
    init(VulkanDeviceMemoryAllocator *dma)
    {
        deviceMemoryAllocator = dma;
        return deviceMemoryAllocator != nullptr;
    }
    void
    deinit()
    {
        deviceMemoryAllocator = nullptr;
    }

    virtual VulkanMemHandle
    allocMemory(
        const VulkanMemAllocateInfo &allocInfo, VkResult *pResult = nullptr) override
    {
        return deviceMemoryAllocator->allocMemory(allocInfo, pResult);
    }
    virtual void
    freeMemory(VulkanMemHandle memHandle) override
    {
        return deviceMemoryAllocator->freeMemory(memHandle);
    }
    virtual VulkanMemInfo
    getMemoryInfo(VulkanMemHandle memHandle) const override
    {
        return deviceMemoryAllocator->getMemoryInfo(memHandle);
    }
    virtual void *
    map(VulkanMemHandle memHandle, VkDeviceSize offset = 0,
        VkDeviceSize size = VK_WHOLE_SIZE, VkResult *pResult = nullptr) override
    {
        return deviceMemoryAllocator->map(memHandle, offset, size, pResult);
    }
    virtual void
    unmap(VulkanMemHandle memHandle) override
    {
        return deviceMemoryAllocator->unmap(memHandle);
    }

    virtual VkDevice
    getDevice() const override
    {
        return deviceMemoryAllocator->getDevice();
    }
    virtual VkPhysicalDevice
    getPhysicalDevice() const override
    {
        return deviceMemoryAllocator->getPhysicalDevice();
    }

    virtual VkDeviceSize
    getMaximumAllocationSize() const override
    {
        return deviceMemoryAllocator->getMaximumAllocationSize();
    }

  private:
    VulkanDeviceMemoryAllocator *deviceMemoryAllocator;
};

#endif
