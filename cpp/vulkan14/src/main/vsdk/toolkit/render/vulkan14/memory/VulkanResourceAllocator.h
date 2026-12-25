#ifndef __VULKAN_RESOURCE_ALLOCATOR__
#define __VULKAN_RESOURCE_ALLOCATOR__

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanImageResource.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanTextureResource.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanMemAllocator.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryCopy/VulkanStagingMemoryManager.h"
#include "vsdk/toolkit/render/vulkan14/samplers/VulkanSamplerPool.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"



class VulkanResourceAllocator {
  public:
    VulkanResourceAllocator(VulkanResourceAllocator const &) = delete;
    VulkanResourceAllocator &operator=(VulkanResourceAllocator const &) = delete;

    VulkanResourceAllocator() = default;
    virtual ~VulkanResourceAllocator();

    void init(VkDevice device, VkPhysicalDevice physicalDevice,
        VulkanMemAllocator *memAlloc,
        VkDeviceSize stagingBlockSize = VULKAN14_DEFAULT_STAGING_BLOCKSIZE,
        VkBufferUsageFlags stagingExtraBufferUsageFlags = 0,
        VulkanSamplerPool *externalSamplerPool = nullptr);

    void deinit();

    VulkanBufferResource createBuffer(const VkBufferCreateInfo &info_,
        const VkMemoryPropertyFlags memUsage_ =
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    VulkanBufferResource createBuffer(VkDeviceSize size_ = 0,
        VkBufferUsageFlags usage_ = VkBufferUsageFlags(),
        const VkMemoryPropertyFlags memUsage_ =
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    VulkanBufferResource createBuffer(const VkCommandBuffer &cmdBuf,
        const VkDeviceSize &size_, const void *data_, VkBufferUsageFlags usage_,
        VkMemoryPropertyFlags memProps = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    template <typename T>
    VulkanBufferResource
    createBuffer(
        const VkCommandBuffer &cmdBuf, const java::ArrayList<T> &data_,
        VkBufferUsageFlags usage_,
        VkMemoryPropertyFlags memProps_ = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)
    {
        return createBuffer(
            cmdBuf, sizeof(T) * data_.size(),
            ArrayListStorage::data(data_), usage_, memProps_);
    }

    VulkanImageResource createImage(const VkImageCreateInfo &info_,
        const VkMemoryPropertyFlags memUsage_ =
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    VulkanImageResource createImage(const VkCommandBuffer &cmdBuf, size_t size_,
        const void *data_, const VkImageCreateInfo &info_,
        const VkImageLayout &layout_ =
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    VulkanTextureResource createTexture(
        const VulkanImageResource &image, const VkImageViewCreateInfo &imageViewCreateInfo);
    VulkanTextureResource createTexture(const VulkanImageResource &image,
        const VkImageViewCreateInfo &imageViewCreateInfo,
        const VkSamplerCreateInfo &samplerCreateInfo);

    void finalizeAndReleaseStaging(VkFence fence = VK_NULL_HANDLE);

    void destroy(VulkanBufferResource &b_);
    void destroy(VulkanTextureResource &t_);

    void *map(const VulkanBufferResource &buffer);
    void unmap(const VulkanBufferResource &buffer);

  protected:
    VkDevice vkDevice{VK_NULL_HANDLE};
    VkPhysicalDevice vkPhysicalDevice{VK_NULL_HANDLE};
    VulkanMemAllocator *memAllocator{nullptr};
    // Owned by this allocator (created in init, deleted in deinit)
    VulkanStagingMemoryManager *stagingMemoryManager{nullptr};
    VulkanSamplerPool *ownedSamplerPool{nullptr};
    // Either ownedSamplerPool or the external pool given to init
    VulkanSamplerPool *samplerPool{nullptr};
};

#endif
