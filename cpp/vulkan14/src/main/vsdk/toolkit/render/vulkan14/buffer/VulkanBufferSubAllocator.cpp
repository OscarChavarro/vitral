
#include "vsdk/toolkit/render/vulkan14/common/VulkanUnsignedMath.h"
#include "vsdk/toolkit/render/vulkan14/buffer/VulkanBufferSubAllocator.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/vulkan14/debug/VulkanDebugUtil.h"
#include "vsdk/toolkit/render/vulkan14/debug/VulkanError.h"
#include <cstdio>
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

void
VulkanBufferSubAllocator::init(VulkanMemAllocator *memAllocatorInput, VkDeviceSize blockSize,
    VkBufferUsageFlags bufferUsageFlags, VkMemoryPropertyFlags memPropFlags,
    bool mapped, const java::ArrayList<uint32_t> &sharingQueueFamilyIndices)
{
    if (!(!memAllocator && "init on already initialized state")) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    memAllocator = memAllocatorInput;
    vkDevice = memAllocatorInput->getDevice();
    this->blockSize = VulkanUnsignedMath::min(blockSize,
        ((uint64_t(1) << VulkanBufferSubAllocatorHandle::BLOCKBITS) - 1) * uint64_t(BASE_ALIGNMENT));
    vkBufferUsageFlags = bufferUsageFlags;
    vkMemoryPropertyFlags = memPropFlags;
    uint32TMemoryTypeIndex = ~0;
    boolKeepLastBlock = true;
    boolMapped = mapped;
    vectorUint32TSharingQueueFamilyIndices.clear();
    for (long int i = 0; i < sharingQueueFamilyIndices.size(); i++) {
        vectorUint32TSharingQueueFamilyIndices.add(sharingQueueFamilyIndices.get(i));
    }

    uint32TFreeBlockIndex = INVALID_ID_INDEX;
    vkDeviceSizeUsedSize = 0;
    vkDeviceSizeAllocatedSize = 0;
}

void
VulkanBufferSubAllocator::deinit()
{
    if (!memAllocator) {
        return;
    }

    free(false);

    vectorBlock.clear();
    memAllocator = nullptr;
}

VulkanBufferSubAllocatorHandle
VulkanBufferSubAllocator::subAllocate(VkDeviceSize size, uint32_t align)
{
    uint32_t usedOffset;
    uint32_t usedSize;
    uint32_t usedAligned;

    uint32_t blockIndex = INVALID_ID_INDEX;

    bool isDedicated =
        VulkanBufferSubAllocatorHandle::needsDedicated(size, align) || size > blockSize;

    if (!isDedicated) {

        for (long int i = 0; i < vectorBlock.size(); i++) {
            auto &block = vectorBlock.get(i);
            if (!block.isDedicated && block.buffer &&
                block.range.subAllocate(
                    (uint32_t)size, align, usedOffset, usedAligned, usedSize)) {
                blockIndex = block.index;
                break;
            }
        }
    }

    if (blockIndex == INVALID_ID_INDEX) {
        if (uint32TFreeBlockIndex != INVALID_ID_INDEX) {
            VulkanBufferSubAllocatorBlock &block = vectorBlock.get(uint32TFreeBlockIndex);
            uint32TFreeBlockIndex = setIndexValue(block.index, uint32TFreeBlockIndex);

            blockIndex = block.index;
        } else {
            uint32_t newIndex = (uint32_t)vectorBlock.size();
            vectorBlock.add(VulkanBufferSubAllocatorBlock{});
            VulkanBufferSubAllocatorBlock &block = vectorBlock.get(newIndex);
            block.index = newIndex;

            blockIndex = newIndex;
        }

        VulkanBufferSubAllocatorBlock &block = vectorBlock.get(blockIndex);
        block.size = VulkanUnsignedMath::max(blockSize, size);
        if (!isDedicated) {

            block.size = block.range.alignedSize((uint32_t)block.size);
        }

        VkResult result = allocBlock(block, blockIndex, block.size);
        VULKAN14_CHECK(result);
        if (result != VK_SUCCESS) {
            freeBlock(block);
            return VulkanBufferSubAllocatorHandle();
        }

        block.isDedicated = isDedicated;

        if (!isDedicated) {

            block.range.init((uint32_t)block.size);
            block.range.subAllocate(
                (uint32_t)size, align, usedOffset, usedAligned, usedSize);
            uint32TRegularBlocks++;
        }
    }

    VulkanBufferSubAllocatorHandle sub;
    if (!sub.setup(blockIndex, isDedicated ? 0 : usedOffset,
            isDedicated ? size : uint64_t(usedSize), isDedicated)) {
        return VulkanBufferSubAllocatorHandle();
    }

    vkDeviceSizeUsedSize += sub.getSize();

    return sub;
}

void
VulkanBufferSubAllocator::subFree(VulkanBufferSubAllocatorHandle sub)
{
    if (!sub) {
        return;
    }

    VulkanBufferSubAllocatorBlock &block = getBlock(sub.blockIndex);
    bool isDedicated = sub.isDedicated();
    if (!isDedicated) {
        block.range.subFree(uint32_t(sub.getOffset()), uint32_t(sub.getSize()));
    }

    vkDeviceSizeUsedSize -= sub.getSize();

    if (isDedicated ||
        (block.range.isEmpty() && (!boolKeepLastBlock || uint32TRegularBlocks > 1))) {
        if (!isDedicated) {
            uint32TRegularBlocks--;
        }
        freeBlock(block);
    }
}

void
VulkanBufferSubAllocator::free(bool onlyEmpty)
{
    for (long int i = 0; i < vectorBlock.size(); i++) {
        auto &block = vectorBlock.get(i);
        if (block.buffer &&
            (!onlyEmpty || (!block.isDedicated && block.range.isEmpty()))) {
            freeBlock(block);
        }
    }

    if (!onlyEmpty) {
        vectorBlock.clear();
        uint32TFreeBlockIndex = INVALID_ID_INDEX;
        vkDeviceSizeUsedSize = 0;
    }
}

void
VulkanBufferSubAllocator::freeBlock(VulkanBufferSubAllocatorBlock &block)
{
    vkDeviceSizeAllocatedSize -= block.size;

    vkDestroyBuffer(vkDevice, block.buffer, nullptr);
    if (block.mapping) {
        memAllocator->unmap(block.memory);
    }
    memAllocator->freeMemory(block.memory);

    if (!block.isDedicated) {
        block.range.deinit();
    }
    block.memory = nullptr;
    block.buffer = VK_NULL_HANDLE;
    block.mapping = nullptr;
    block.isDedicated = false;

    uint32TFreeBlockIndex = setIndexValue(block.index, uint32TFreeBlockIndex);
}

VkResult
VulkanBufferSubAllocator::allocBlock(VulkanBufferSubAllocatorBlock &block, uint32_t index, VkDeviceSize size)
{

    java::String debugName = stringDebugName + ":block:" +
        java::String::valueOf(static_cast<unsigned int>(index));

    VkResult result;
    VkBufferCreateInfo createInfo = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    createInfo.size = size;
    createInfo.usage = vkBufferUsageFlags;
    createInfo.sharingMode = vectorUint32TSharingQueueFamilyIndices.size() > 1
                                 ? VK_SHARING_MODE_CONCURRENT
                                 : VK_SHARING_MODE_EXCLUSIVE;
    createInfo.pQueueFamilyIndices = ArrayListStorage::data(vectorUint32TSharingQueueFamilyIndices);
    createInfo.queueFamilyIndexCount =
        static_cast<uint32_t>(vectorUint32TSharingQueueFamilyIndices.size());

    VkBuffer buffer = VK_NULL_HANDLE;
    result = vkCreateBuffer(vkDevice, &createInfo, nullptr, &buffer);
    if (result != VK_SUCCESS) {
        VULKAN14_CHECK(result);
        return result;
    }
    VulkanDebugUtil(vkDevice).setObjectName(buffer, debugName);

    VkMemoryRequirements2 memReqs = {VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2};
    VkBufferMemoryRequirementsInfo2 bufferReqs = {
        VK_STRUCTURE_TYPE_BUFFER_MEMORY_REQUIREMENTS_INFO_2};

    bufferReqs.buffer = buffer;
    vkGetBufferMemoryRequirements2(vkDevice, &bufferReqs, &memReqs);

    if (uint32TMemoryTypeIndex == ~0u) {
        VkPhysicalDeviceMemoryProperties memoryProperties;
        vkGetPhysicalDeviceMemoryProperties(
            memAllocator->getPhysicalDevice(), &memoryProperties);

        VkMemoryPropertyFlags memProps = vkMemoryPropertyFlags;

        for (uint32_t memoryTypeIndex = 0;
             memoryTypeIndex < memoryProperties.memoryTypeCount;
             ++memoryTypeIndex) {
            if ((memReqs.memoryRequirements.memoryTypeBits &
                    (1 << memoryTypeIndex)) &&
                (memoryProperties.memoryTypes[memoryTypeIndex].propertyFlags &
                    memProps) == memProps) {
                uint32TMemoryTypeIndex = memoryTypeIndex;
                break;
            }
        }
    }

    if (uint32TMemoryTypeIndex == ~0u) {
        if (!(false && "could not find memoryTypeIndex\n")) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }
        vkDestroyBuffer(vkDevice, buffer, nullptr);
        return VK_ERROR_INCOMPATIBLE_DRIVER;
    }

    VulkanMemAllocateInfo memAllocateInfo(
        memReqs.memoryRequirements, vkMemoryPropertyFlags, false);
    if (vkBufferUsageFlags & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT) {
        memAllocateInfo.setAllocationFlags(
            VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT);
    }

    VulkanMemHandle memory = memAllocator->allocMemory(memAllocateInfo, &result);
    if (result != VK_SUCCESS) {
        if (!(false && "could not allocate buffer\n")) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }
        vkDestroyBuffer(vkDevice, buffer, nullptr);
        return result;
    }

    VulkanMemInfo memInfo = memAllocator->getMemoryInfo(memory);

    VkBindBufferMemoryInfo bindInfos = {
        VK_STRUCTURE_TYPE_BIND_BUFFER_MEMORY_INFO};
    bindInfos.buffer = buffer;
    bindInfos.memory = memInfo.memory;
    bindInfos.memoryOffset = memInfo.offset;

    result = vkBindBufferMemory2(vkDevice, 1, &bindInfos);

    if (result == VK_SUCCESS) {
        if (boolMapped) {
            block.mapping = static_cast<uint8_t *>(memAllocator->map(memory));
        } else {
            block.mapping = nullptr;
        }

        if (!boolMapped || block.mapping) {
            if (vkBufferUsageFlags &
                VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT) {
                VkBufferDeviceAddressInfo info = {
                    VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
                info.buffer = buffer;
                block.address = vkGetBufferDeviceAddress(vkDevice, &info);
            }

            block.memory = memory;
            block.buffer = buffer;
            vkDeviceSizeAllocatedSize += block.size;
            return result;
        }
    }

    VULKAN14_CHECK(result);
    vkDestroyBuffer(vkDevice, buffer, nullptr);
    memAllocator->freeMemory(memory);
    return result;
}
