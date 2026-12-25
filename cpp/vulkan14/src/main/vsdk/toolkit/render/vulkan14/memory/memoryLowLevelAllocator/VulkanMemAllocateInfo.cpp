
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanMemAllocator.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanBakedAllocateInfo.h"
#include <cstdio>

VulkanMemAllocateInfo::VulkanMemAllocateInfo(const VkMemoryRequirements &memReqs,
    VkMemoryPropertyFlags memProps, bool isTilingOptimal)
    : memoryRequirements(memReqs), memoryProperties(memProps),
      tilingOptimal(isTilingOptimal)
{
}

VulkanMemAllocateInfo::VulkanMemAllocateInfo(
    VkDevice device, VkBuffer buffer, VkMemoryPropertyFlags memProps)
{
    VkBufferMemoryRequirementsInfo2 bufferReqs = {
        VK_STRUCTURE_TYPE_BUFFER_MEMORY_REQUIREMENTS_INFO_2, nullptr, buffer};
    VkMemoryDedicatedRequirements dedicatedRegs = {
        VK_STRUCTURE_TYPE_MEMORY_DEDICATED_REQUIREMENTS};
    VkMemoryRequirements2 memReqs = {
        VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2, &dedicatedRegs};

    vkGetBufferMemoryRequirements2(device, &bufferReqs, &memReqs);

    memoryRequirements = memReqs.memoryRequirements;
    memoryProperties = memProps;

    if (dedicatedRegs.requiresDedicatedAllocation) {
        setDedicatedBuffer(buffer);
    }

    setTilingOptimal(false);
}

VulkanMemAllocateInfo::VulkanMemAllocateInfo(VkDevice device, VkImage image,
    VkMemoryPropertyFlags memProps, bool allowDedicatedAllocation)
{
    VkImageMemoryRequirementsInfo2 imageReqs = {
        VK_STRUCTURE_TYPE_IMAGE_MEMORY_REQUIREMENTS_INFO_2, nullptr, image};
    VkMemoryDedicatedRequirements dedicatedRegs = {
        VK_STRUCTURE_TYPE_MEMORY_DEDICATED_REQUIREMENTS};
    VkMemoryRequirements2 memReqs = {
        VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2, &dedicatedRegs};

    vkGetImageMemoryRequirements2(device, &imageReqs, &memReqs);

    memoryRequirements = memReqs.memoryRequirements;
    memoryProperties = memProps;

    if (dedicatedRegs.requiresDedicatedAllocation ||
        (dedicatedRegs.prefersDedicatedAllocation &&
            allowDedicatedAllocation)) {
        setDedicatedImage(image);
    }

    setTilingOptimal(true);
}

VulkanMemAllocateInfo &
VulkanMemAllocateInfo::setDedicatedImage(VkImage image)
{
    if (!(!dedicatedBuffer)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    dedicatedImage = image;

    return *this;
}

VulkanMemAllocateInfo &
VulkanMemAllocateInfo::setDedicatedBuffer(VkBuffer buffer)
{
    if (!(!dedicatedImage)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    dedicatedBuffer = buffer;

    return *this;
}

VulkanMemAllocateInfo &
VulkanMemAllocateInfo::setAllocationFlags(VkMemoryAllocateFlags flags)
{
    allocationFlags |= flags;
    return *this;
}

VulkanMemAllocateInfo &
VulkanMemAllocateInfo::setTilingOptimal(bool isTilingOptimal)
{
    tilingOptimal = isTilingOptimal;
    return *this;
}

uint32_t
VulkanMemAllocateInfo::findMemoryType(const VkPhysicalDeviceMemoryProperties &memoryProperties,
    uint32_t typeBits, const VkMemoryPropertyFlags &properties)
{
    for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; i++) {
        if (((typeBits & (1 << i)) > 0) &&
            (memoryProperties.memoryTypes[i].propertyFlags & properties) ==
                properties) {
            return i;
        }
    }
    if (!(false)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    return ~0u;
}

bool
VulkanMemAllocateInfo::fillBakedAllocateInfo(const VkPhysicalDeviceMemoryProperties &physMemProps,
    const VulkanMemAllocateInfo &info, VulkanBakedAllocateInfo &baked)
{
    baked.memAllocInfo.allocationSize = info.getMemoryRequirements().size;
    baked.memAllocInfo.memoryTypeIndex =
        findMemoryType(physMemProps, info.getMemoryRequirements().memoryTypeBits,
            info.getMemoryProperties());

    if (info.getDedicatedBuffer() || info.getDedicatedImage()) {
        baked.dedicatedInfo.pNext = baked.memAllocInfo.pNext;
        baked.memAllocInfo.pNext = &baked.dedicatedInfo;

        baked.dedicatedInfo.buffer = info.getDedicatedBuffer();
        baked.dedicatedInfo.image = info.getDedicatedImage();
    }

    if (info.getAllocationFlags()) {
        baked.flagsInfo.pNext = baked.memAllocInfo.pNext;
        baked.memAllocInfo.pNext = &baked.flagsInfo;

        baked.flagsInfo.flags = info.getAllocationFlags();
    }

    return true;
}
