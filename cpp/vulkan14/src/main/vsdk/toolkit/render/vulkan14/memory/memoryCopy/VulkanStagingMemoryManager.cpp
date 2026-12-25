#include <cstdio>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/vulkan14/memory/memoryCopy/VulkanStagingMemoryManager.h"

#include "vsdk/toolkit/render/vulkan14/debug/VulkanDebugUtil.h"
#include "vsdk/toolkit/render/vulkan14/debug/VulkanError.h"

void
VulkanStagingMemoryManager::init(VulkanMemAllocator *memAllocator,
    VkDeviceSize stagingBlockSize, VkBufferUsageFlags extraBufferUsageFlags)
{
    if (!(!vkDevice)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    vkDevice = memAllocator->getDevice();

    bufferSubAllocatorToDevice.init(memAllocator, stagingBlockSize,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT |
            extraBufferUsageFlags,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
            VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        true);
    bufferSubAllocatorFromDevice.init(memAllocator, stagingBlockSize,
        VK_BUFFER_USAGE_TRANSFER_DST_BIT | extraBufferUsageFlags,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
            VK_MEMORY_PROPERTY_HOST_COHERENT_BIT |
            VK_MEMORY_PROPERTY_HOST_CACHED_BIT,
        true);

    uint32TFreeStagingIndex = INVALID_ID_INDEX;
    uint32TStagingIndex = newStagingIndex();

    setFreeUnusedOnRelease(true);
}

void
VulkanStagingMemoryManager::deinit()
{
    if (!vkDevice) {
        return;
    }

    free();

    bufferSubAllocatorFromDevice.deinit();
    bufferSubAllocatorToDevice.deinit();

    for (long int i = 0; i < vectorStagingSet.size(); i++) {
        delete vectorStagingSet.get(i);
    }
    vectorStagingSet.clear();
    vkDevice = VK_NULL_HANDLE;
}

void *
VulkanStagingMemoryManager::cmdToImage(VkCommandBuffer cmd, VkImage image,
    const VkOffset3D &offset, const VkExtent3D &extent,
    const VkImageSubresourceLayers &subresource, VkDeviceSize size,
    const void *data, VkImageLayout layout)
{
    if (!image) {
        return nullptr;
    }

    VkBuffer srcBuffer;
    VkDeviceSize srcOffset;

    void *mapping = getStagingSpace(size, srcBuffer, srcOffset, true);

    if (!(mapping)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    if (data) {
        memcpy(mapping, data, size);
    }

    VkBufferImageCopy cpy;
    cpy.bufferOffset = srcOffset;
    cpy.bufferRowLength = 0;
    cpy.bufferImageHeight = 0;
    cpy.imageSubresource = subresource;
    cpy.imageOffset = offset;
    cpy.imageExtent = extent;

    vkCmdCopyBufferToImage(cmd, srcBuffer, image, layout, 1, &cpy);

    return data ? nullptr : mapping;
}

void *
VulkanStagingMemoryManager::cmdToBuffer(VkCommandBuffer cmd, VkBuffer buffer,
    VkDeviceSize offset, VkDeviceSize size, const void *data)
{
    if (!size || !buffer) {
        return nullptr;
    }

    VkBuffer srcBuffer;
    VkDeviceSize srcOffset;

    void *mapping = getStagingSpace(size, srcBuffer, srcOffset, true);

    if (!(mapping)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    if (data) {
        memcpy(mapping, data, size);
    }

    VkBufferCopy cpy;
    cpy.size = size;
    cpy.srcOffset = srcOffset;
    cpy.dstOffset = offset;

    vkCmdCopyBuffer(cmd, srcBuffer, buffer, 1, &cpy);

    return data ? nullptr : (void *)mapping;
}

void
VulkanStagingMemoryManager::finalizeResources(VkFence fence)
{
    if (vectorStagingSet.get(uint32TStagingIndex)->vectorStagingMemoryEntry.size() == 0) {
        return;
    }

    vectorStagingSet.get(uint32TStagingIndex)->vkFence = fence;
    vectorStagingSet.get(uint32TStagingIndex)->boolManualSet = false;
    uint32TStagingIndex = newStagingIndex();
}

void *
VulkanStagingMemoryManager::getStagingSpace(
    VkDeviceSize size, VkBuffer &buffer, VkDeviceSize &offset, bool toDevice)
{
    if (!(vectorStagingSet.get(uint32TStagingIndex)->uint32TIndex == uint32TStagingIndex &&
            "illegal index, did you forget finalizeResources")) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    VulkanBufferSubAllocatorHandle handle = toDevice
                                            ? bufferSubAllocatorToDevice.subAllocate(size)
                                            : bufferSubAllocatorFromDevice.subAllocate(size);
    if (!(handle)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    VulkanBufferSubAllocatorBinding info =
        toDevice ? bufferSubAllocatorToDevice.getSubBinding(handle)
                 : bufferSubAllocatorFromDevice.getSubBinding(handle);
    buffer = info.buffer;
    offset = info.offset;

    vectorStagingSet.get(uint32TStagingIndex)->vectorStagingMemoryEntry.add({handle, toDevice});

    return toDevice ? bufferSubAllocatorToDevice.getSubMapping(handle)
                    : bufferSubAllocatorFromDevice.getSubMapping(handle);
}

void
VulkanStagingMemoryManager::releaseResources(uint32_t stagingID)
{
    if (stagingID == INVALID_ID_INDEX) {
        return;
    }

    VulkanStagingSet &set = *vectorStagingSet.get(stagingID);
    if (!(set.uint32TIndex == stagingID)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    for (long int i = 0; i < set.vectorStagingMemoryEntry.size(); i++) {
        auto &itentry = set.vectorStagingMemoryEntry.get(i);
        if (itentry.boolToDevice) {
            bufferSubAllocatorToDevice.subFree(itentry.bufferSubAllocatorHandle);
        } else {
            bufferSubAllocatorFromDevice.subFree(itentry.bufferSubAllocatorHandle);
        }
    }
    set.vectorStagingMemoryEntry.clear();

    uint32TFreeStagingIndex = setIndexValue(set.uint32TIndex, uint32TFreeStagingIndex);
}

void
VulkanStagingMemoryManager::releaseResources()
{
    for (long int i = 0; i < vectorStagingSet.size(); i++) {
        auto *itset = vectorStagingSet.get(i);
        if (itset->vectorStagingMemoryEntry.size() != 0 && !itset->boolManualSet &&
            (!itset->vkFence ||
                vkGetFenceStatus(vkDevice, itset->vkFence) == VK_SUCCESS)) {
            releaseResources(itset->uint32TIndex);
            itset->vkFence = nullptr;
            itset->boolManualSet = false;
        }
    }

    if (uint32TStagingIndex == 0 && uint32TFreeStagingIndex == 0) {
        uint32TFreeStagingIndex = setIndexValue(vectorStagingSet.get(0)->uint32TIndex, 0);
    }
}

void
VulkanStagingMemoryManager::free()
{
    bufferSubAllocatorToDevice.free(false);
    bufferSubAllocatorFromDevice.free(false);
}

uint32_t
VulkanStagingMemoryManager::newStagingIndex()
{

    if (uint32TFreeStagingIndex != INVALID_ID_INDEX) {
        uint32_t newIndex = uint32TFreeStagingIndex;

        uint32TFreeStagingIndex = setIndexValue(vectorStagingSet.get(newIndex)->uint32TIndex, newIndex);
        if (!(vectorStagingSet.get(newIndex)->uint32TIndex == newIndex)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }
        return vectorStagingSet.get(newIndex)->uint32TIndex;
    }

    uint32_t newIndex = (uint32_t)vectorStagingSet.size();

    VulkanStagingSet *info = new VulkanStagingSet();
    info->uint32TIndex = newIndex;
    vectorStagingSet.add(info);

    if (!(vectorStagingSet.get(newIndex)->uint32TIndex == newIndex)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    return newIndex;
}
