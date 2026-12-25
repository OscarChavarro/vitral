
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocatorDma.h"
#include <cstdio>

#include "vsdk/toolkit/render/vulkan14/debug/VulkanError.h"
#include "vsdk/toolkit/render/vulkan14/image/VulkanImages.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanMemAllocatorDma.h"

VulkanResourceAllocator::~VulkanResourceAllocator() { deinit(); }

void
VulkanResourceAllocator::init(VkDevice device, VkPhysicalDevice physicalDevice,
    VulkanMemAllocator *memAlloc, VkDeviceSize stagingBlockSize,
    VkBufferUsageFlags stagingExtraBufferUsageFlags,
    VulkanSamplerPool *externalSamplerPool)
{
    vkDevice = device;
    vkPhysicalDevice = physicalDevice;
    memAllocator = memAlloc;

    if (externalSamplerPool) {
        samplerPool = externalSamplerPool;
    } else {
        ownedSamplerPool = new VulkanSamplerPool();
        ownedSamplerPool->init(device);
        samplerPool = ownedSamplerPool;
    }

    stagingMemoryManager = new VulkanStagingMemoryManager(
        memAlloc, stagingBlockSize, stagingExtraBufferUsageFlags);
}

void
VulkanResourceAllocator::deinit()
{
    if (ownedSamplerPool != nullptr) {
        ownedSamplerPool->deinit();
        delete ownedSamplerPool;
        ownedSamplerPool = nullptr;
    }
    if (stagingMemoryManager != nullptr) {
        delete stagingMemoryManager;
        stagingMemoryManager = nullptr;
    }
    samplerPool = nullptr;
}

VulkanBufferResource
VulkanResourceAllocator::createBuffer(
    const VkBufferCreateInfo &info_, const VkMemoryPropertyFlags memProperties_)
{
    VulkanBufferResource resultBuffer;

    VULKAN14_CHECK(vkCreateBuffer(vkDevice, &info_, nullptr, &resultBuffer.buffer));

    VkMemoryRequirements2 memReqs{VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2};
    VkMemoryDedicatedRequirements dedicatedRegs = {
        VK_STRUCTURE_TYPE_MEMORY_DEDICATED_REQUIREMENTS};
    VkBufferMemoryRequirementsInfo2 bufferReqs{
        VK_STRUCTURE_TYPE_BUFFER_MEMORY_REQUIREMENTS_INFO_2};

    memReqs.pNext = &dedicatedRegs;
    bufferReqs.buffer = resultBuffer.buffer;

    vkGetBufferMemoryRequirements2(vkDevice, &bufferReqs, &memReqs);

    VulkanMemAllocateInfo allocInfo(
        memReqs.memoryRequirements, memProperties_, false);

    if (info_.usage & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT) {
        allocInfo.setAllocationFlags(VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT);
    }
    if (dedicatedRegs.requiresDedicatedAllocation) {
        allocInfo.setDedicatedBuffer(resultBuffer.buffer);
    }

    resultBuffer.memHandle = memAllocator->allocMemory(allocInfo);
    if (resultBuffer.memHandle) {
        const auto memInfo = memAllocator->getMemoryInfo(resultBuffer.memHandle);

        VULKAN14_CHECK(vkBindBufferMemory(
            vkDevice, resultBuffer.buffer, memInfo.memory, memInfo.offset));
    } else {
        destroy(resultBuffer);
    }

    if (info_.usage & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT) {
        VkBufferDeviceAddressInfo info = {
            VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
        info.buffer = resultBuffer.buffer;
        // Core since Vulkan 1.2: no extension entry point needed
        resultBuffer.address = vkGetBufferDeviceAddress(vkDevice, &info);
    }

    return resultBuffer;
}

VulkanBufferResource
VulkanResourceAllocator::createBuffer(VkDeviceSize size_, VkBufferUsageFlags usage_,
    const VkMemoryPropertyFlags memUsage_)
{
    VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    info.size = size_;
    info.usage = usage_ | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

    return createBuffer(info, memUsage_);
}

VulkanBufferResource
VulkanResourceAllocator::createBuffer(const VkCommandBuffer &cmdBuf,
    const VkDeviceSize &size_, const void *data_, VkBufferUsageFlags usage_,
    VkMemoryPropertyFlags memProps)
{
    VkBufferCreateInfo createInfoR{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    createInfoR.size = size_;
    createInfoR.usage = usage_ | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VulkanBufferResource resultBuffer = createBuffer(createInfoR, memProps);

    if (data_) {
        stagingMemoryManager->cmdToBuffer(cmdBuf, resultBuffer.buffer, 0, size_, data_);
    }

    return resultBuffer;
}

VulkanImageResource
VulkanResourceAllocator::createImage(
    const VkImageCreateInfo &info_, const VkMemoryPropertyFlags memUsage_)
{
    VulkanImageResource resultImage;

    VULKAN14_CHECK(vkCreateImage(vkDevice, &info_, nullptr, &resultImage.image));

    VkMemoryRequirements2 memReqs{VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2};
    VkMemoryDedicatedRequirements dedicatedRegs = {
        VK_STRUCTURE_TYPE_MEMORY_DEDICATED_REQUIREMENTS};
    VkImageMemoryRequirementsInfo2 imageReqs{
        VK_STRUCTURE_TYPE_IMAGE_MEMORY_REQUIREMENTS_INFO_2};

    imageReqs.image = resultImage.image;
    memReqs.pNext = &dedicatedRegs;

    vkGetImageMemoryRequirements2(vkDevice, &imageReqs, &memReqs);

    VulkanMemAllocateInfo allocInfo(memReqs.memoryRequirements, memUsage_, true);
    if (dedicatedRegs.requiresDedicatedAllocation) {
        allocInfo.setDedicatedImage(resultImage.image);
    }

    resultImage.memHandle = memAllocator->allocMemory(allocInfo);
    if (resultImage.memHandle) {
        const auto memInfo = memAllocator->getMemoryInfo(resultImage.memHandle);

        VULKAN14_CHECK(vkBindImageMemory(
            vkDevice, resultImage.image, memInfo.memory, memInfo.offset));
    } else {
        vkDestroyImage(vkDevice, resultImage.image, nullptr);
        resultImage = VulkanImageResource();
    }
    return resultImage;
}

VulkanImageResource
VulkanResourceAllocator::createImage(const VkCommandBuffer &cmdBuf, size_t size_,
    const void *data_, const VkImageCreateInfo &info_,
    const VkImageLayout &layout_)
{
    VulkanImageResource resultImage = createImage(info_, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    if (data_ != nullptr) {

        VkImageSubresourceRange subresourceRange{};
        subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        subresourceRange.baseArrayLayer = 0;
        subresourceRange.baseMipLevel = 0;
        subresourceRange.layerCount = 1;
        subresourceRange.levelCount = info_.mipLevels;

        VulkanImages::cmdBarrierImageLayout(cmdBuf, resultImage.image,
            VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            subresourceRange);

        VkOffset3D offset = {0};
        VkImageSubresourceLayers subresource = {0};
        subresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        subresource.layerCount = 1;

        stagingMemoryManager->cmdToImage(cmdBuf, resultImage.image, offset, info_.extent,
            subresource, size_, data_);

        VulkanImages::cmdBarrierImageLayout(cmdBuf, resultImage.image,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, layout_);
    } else {

        VulkanImages::cmdBarrierImageLayout(
            cmdBuf, resultImage.image, VK_IMAGE_LAYOUT_UNDEFINED, layout_);
    }

    return resultImage;
}

VulkanTextureResource
VulkanResourceAllocator::createTexture(const VulkanImageResource &image,
    const VkImageViewCreateInfo &imageViewCreateInfo,
    const VkSamplerCreateInfo &samplerCreateInfo)
{
    VulkanTextureResource resultTexture = createTexture(image, imageViewCreateInfo);
    resultTexture.descriptor.sampler =
        samplerPool->acquireSampler(samplerCreateInfo);

    return resultTexture;
}

VulkanTextureResource
VulkanResourceAllocator::createTexture(
    const VulkanImageResource &image, const VkImageViewCreateInfo &imageViewCreateInfo)
{
    VulkanTextureResource resultTexture;
    resultTexture.image = image.image;
    resultTexture.memHandle = image.memHandle;
    resultTexture.descriptor.imageLayout =
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    if (!(imageViewCreateInfo.image == image.image)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    VULKAN14_CHECK(vkCreateImageView(vkDevice, &imageViewCreateInfo, nullptr,
        &resultTexture.descriptor.imageView));

    return resultTexture;
}

void
VulkanResourceAllocator::finalizeAndReleaseStaging(VkFence fence)
{
    stagingMemoryManager->finalizeResources(fence);
    stagingMemoryManager->releaseResources();
}

void
VulkanResourceAllocator::destroy(VulkanBufferResource &b_)
{
    vkDestroyBuffer(vkDevice, b_.buffer, nullptr);
    memAllocator->freeMemory(b_.memHandle);
    b_ = VulkanBufferResource();
}

void
VulkanResourceAllocator::destroy(VulkanTextureResource &t_)
{
    vkDestroyImageView(vkDevice, t_.descriptor.imageView, nullptr);
    vkDestroyImage(vkDevice, t_.image, nullptr);
    memAllocator->freeMemory(t_.memHandle);

    if (t_.descriptor.sampler) {
        samplerPool->releaseSampler(t_.descriptor.sampler);
    }

    t_ = VulkanTextureResource();
}

void *
VulkanResourceAllocator::map(const VulkanBufferResource &buffer)
{
    void *pData = memAllocator->map(buffer.memHandle);
    return pData;
}

void
VulkanResourceAllocator::unmap(const VulkanBufferResource &buffer)
{
    memAllocator->unmap(buffer.memHandle);
}
