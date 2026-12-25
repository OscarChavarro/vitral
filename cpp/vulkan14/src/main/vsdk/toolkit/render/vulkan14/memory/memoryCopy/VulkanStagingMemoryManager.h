#ifndef __VULKAN_STAGING_MEMORY_MANAGER__
#define __VULKAN_STAGING_MEMORY_MANAGER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

#include "vsdk/toolkit/render/vulkan14/buffer/VulkanBufferSubAllocator.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryCopy/VulkanStagingMemorySetID.h"
#include <vulkan/vulkan_core.h>
#include "vsdk/toolkit/render/vulkan14/memory/memoryCopy/VulkanStagingMemoryEntry.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryCopy/VulkanStagingSet.h"

#define VULKAN14_DEFAULT_STAGING_BLOCKSIZE (VkDeviceSize(64) * 1024 * 1024)

class VulkanStagingMemoryManager {
  public:
    static const uint32_t INVALID_ID_INDEX = ~0;

    VulkanStagingMemoryManager(VulkanStagingMemoryManager const &) = delete;
    VulkanStagingMemoryManager &operator=(VulkanStagingMemoryManager const &) = delete;

    VulkanStagingMemoryManager()
    {
        stringDebugName = java::String("StagingMemManager:") +
            java::String::valueOf(static_cast<unsigned long long>(reinterpret_cast<uint64_t>(this)));
    }
    VulkanStagingMemoryManager(VulkanMemAllocator *memAllocator,
        VkDeviceSize stagingBlockSize = VULKAN14_DEFAULT_STAGING_BLOCKSIZE,
        VkBufferUsageFlags extraBufferUsageFlags = 0)
    {
        init(memAllocator, stagingBlockSize, extraBufferUsageFlags);
    }

    virtual ~VulkanStagingMemoryManager() { deinit(); }

    void init(VulkanMemAllocator *memAllocator,
        VkDeviceSize stagingBlockSize = VULKAN14_DEFAULT_STAGING_BLOCKSIZE,
        VkBufferUsageFlags extraBufferUsageFlags = 0);
    void deinit();

    VkDeviceSize
    getBlockSize() const
    {
        return bufferSubAllocatorToDevice.getBlockSize();
    }

    void
    setFreeUnusedOnRelease(bool state)
    {
        bufferSubAllocatorToDevice.setKeepLastBlockOnFree(!state);
        bufferSubAllocatorFromDevice.setKeepLastBlockOnFree(!state);
    }

    void *cmdToImage(VkCommandBuffer cmd, VkImage image,
        const VkOffset3D &offset, const VkExtent3D &extent,
        const VkImageSubresourceLayers &subresource, VkDeviceSize size,
        const void *data,
        VkImageLayout layout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

    template <class T>
    T *
    cmdToImageT(VkCommandBuffer cmd, VkImage image, const VkOffset3D &offset,
        const VkExtent3D &extent, const VkImageSubresourceLayers &subresource,
        VkDeviceSize size, const void *data,
        VkImageLayout layout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
    {
        return (T *)cmdToImage(
            cmd, image, offset, extent, subresource, size, data, layout);
    }

    void *cmdToBuffer(VkCommandBuffer cmd, VkBuffer buffer, VkDeviceSize offset,
        VkDeviceSize size, const void *data);

    template <class T>
    T *
    cmdToBufferT(VkCommandBuffer cmd, VkBuffer buffer, VkDeviceSize offset,
        VkDeviceSize size)
    {
        return (T *)cmdToBuffer(cmd, buffer, offset, size, nullptr);
    }

    void finalizeResources(VkFence fence = VK_NULL_HANDLE);

    void releaseResources();

  protected:


    VkDevice vkDevice = VK_NULL_HANDLE;

    VulkanBufferSubAllocator bufferSubAllocatorToDevice;
    VulkanBufferSubAllocator bufferSubAllocatorFromDevice;

    java::ArrayList<VulkanStagingSet *> vectorStagingSet;

    uint32_t uint32TStagingIndex;

    uint32_t uint32TFreeStagingIndex;

    java::String stringDebugName;

    uint32_t
    setIndexValue(uint32_t &index, uint32_t newValue)
    {
        uint32_t oldValue = index;
        index = newValue;
        return oldValue;
    }

    void free();

    uint32_t newStagingIndex();

    void *getStagingSpace(VkDeviceSize size, VkBuffer &buffer,
        VkDeviceSize &offset, bool toDevice);

    void releaseResources(uint32_t stagingID);
};

#endif
