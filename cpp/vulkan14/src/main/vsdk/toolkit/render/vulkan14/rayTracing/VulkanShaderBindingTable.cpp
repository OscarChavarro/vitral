#include <cstdio>
#include <cstring>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/vulkan14/common/VulkanAlignmentUtils.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanShaderBindingTable.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

static VkStridedDeviceAddressRegionKHR
emptyRegion()
{
    VkStridedDeviceAddressRegionKHR region;
    region.deviceAddress = 0;
    region.stride = 0;
    region.size = 0;
    return region;
}

VulkanShaderBindingTable::VulkanShaderBindingTable()
    : vkDevice(VK_NULL_HANDLE), resourceAllocator(nullptr),
      raygenRegion(emptyRegion()), missRegion(emptyRegion()),
      hitRegion(emptyRegion()), callableRegion(emptyRegion())
{
}

bool
VulkanShaderBindingTable::create(VkDevice device,
    VulkanResourceAllocator *allocator, VkPipeline pipeline,
    const VkPhysicalDeviceRayTracingPipelinePropertiesKHR &properties,
    uint32_t missCount, uint32_t hitCount, uint32_t callableCount,
    uint32_t raygenCount)
{
    vkDevice = device;
    resourceAllocator = allocator;

    const uint32_t handleCount =
        raygenCount + missCount + hitCount + callableCount;
    const uint32_t handleSize = properties.shaderGroupHandleSize;
    const uint32_t handleSizeAligned = VulkanAlignmentUtils::alignUp(
        handleSize, properties.shaderGroupHandleAlignment);
    const uint32_t baseAlignment = properties.shaderGroupBaseAlignment;

    // The ray generation region holds one record: its size equals its stride
    raygenRegion = emptyRegion();
    raygenRegion.stride =
        VulkanAlignmentUtils::alignUp(handleSizeAligned, baseAlignment);
    raygenRegion.size = raygenRegion.stride;
    missRegion = emptyRegion();
    missRegion.stride = handleSizeAligned;
    missRegion.size = VulkanAlignmentUtils::alignUp(
        missCount * handleSizeAligned, baseAlignment);
    hitRegion = emptyRegion();
    hitRegion.stride = handleSizeAligned;
    hitRegion.size = VulkanAlignmentUtils::alignUp(
        hitCount * handleSizeAligned, baseAlignment);
    callableRegion = emptyRegion();
    if (callableCount > 0) {
        callableRegion.stride = handleSizeAligned;
        callableRegion.size = VulkanAlignmentUtils::alignUp(
            callableCount * handleSizeAligned, baseAlignment);
    }

    const uint32_t dataSize = handleCount * handleSize;
    java::ArrayList<uint8_t> handles;
    for (uint32_t i = 0; i < dataSize; i++) {
        handles.add(0);
    }
    if (vkGetRayTracingShaderGroupHandlesKHR(device, pipeline, 0, handleCount,
            dataSize, ArrayListStorage::data(handles)) != VK_SUCCESS) {
        fprintf(stderr, "VulkanShaderBindingTable: cannot read group handles\n");
        return false;
    }

    const VkDeviceSize sbtSize = raygenRegion.size + missRegion.size +
                                 hitRegion.size + callableRegion.size;
    buffer = resourceAllocator->createBuffer(sbtSize,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT |
            VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT |
            VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
            VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    VkBufferDeviceAddressInfo addressInfo{
        VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
    addressInfo.buffer = buffer.buffer;
    const VkDeviceAddress sbtAddress =
        vkGetBufferDeviceAddress(device, &addressInfo);
    raygenRegion.deviceAddress = sbtAddress;
    missRegion.deviceAddress = sbtAddress + raygenRegion.size;
    hitRegion.deviceAddress = missRegion.deviceAddress + missRegion.size;
    if (callableCount > 0) {
        callableRegion.deviceAddress = hitRegion.deviceAddress + hitRegion.size;
    }

    uint8_t *mapped =
        reinterpret_cast<uint8_t *>(resourceAllocator->map(buffer));
    uint32_t handleIndex = 0;
    // Only the first ray generation record is reachable from the region
    memcpy(mapped, ArrayListStorage::data(handles), handleSize);
    handleIndex += raygenCount;
    uint8_t *data = mapped + raygenRegion.size;
    for (uint32_t i = 0; i < missCount; i++, handleIndex++) {
        memcpy(data, ArrayListStorage::data(handles) + handleIndex * handleSize, handleSize);
        data += missRegion.stride;
    }
    data = mapped + raygenRegion.size + missRegion.size;
    for (uint32_t i = 0; i < hitCount; i++, handleIndex++) {
        memcpy(data, ArrayListStorage::data(handles) + handleIndex * handleSize, handleSize);
        data += hitRegion.stride;
    }
    data = mapped + raygenRegion.size + missRegion.size + hitRegion.size;
    for (uint32_t i = 0; i < callableCount; i++, handleIndex++) {
        memcpy(data, ArrayListStorage::data(handles) + handleIndex * handleSize, handleSize);
        data += callableRegion.stride;
    }
    resourceAllocator->unmap(buffer);
    resourceAllocator->finalizeAndReleaseStaging();
    return true;
}

void
VulkanShaderBindingTable::destroy()
{
    if (resourceAllocator != nullptr) {
        resourceAllocator->destroy(buffer);
    }
    raygenRegion = emptyRegion();
    missRegion = emptyRegion();
    hitRegion = emptyRegion();
    callableRegion = emptyRegion();
}

void
VulkanShaderBindingTable::cmdTraceRays(
    VkCommandBuffer cmd, uint32_t width, uint32_t height, uint32_t depth) const
{
    vkCmdTraceRaysKHR(cmd, &raygenRegion, &missRegion, &hitRegion,
        &callableRegion, width, height, depth);
}

const VkStridedDeviceAddressRegionKHR &
VulkanShaderBindingTable::getRaygenRegion() const
{
    return raygenRegion;
}

const VkStridedDeviceAddressRegionKHR &
VulkanShaderBindingTable::getMissRegion() const
{
    return missRegion;
}

const VkStridedDeviceAddressRegionKHR &
VulkanShaderBindingTable::getHitRegion() const
{
    return hitRegion;
}

const VkStridedDeviceAddressRegionKHR &
VulkanShaderBindingTable::getCallableRegion() const
{
    return callableRegion;
}
