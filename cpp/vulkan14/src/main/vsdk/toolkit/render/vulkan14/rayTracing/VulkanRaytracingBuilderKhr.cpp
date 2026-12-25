
#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanRaytracingBuilderKhr.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanAccelerationStructureAllocator.h"
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanAccelerationStructures.h"
#include <cstdio>

void
VulkanRaytracingBuilderKhr::setup(
    const VkDevice &device, VulkanResourceAllocator *allocator, uint32_t queueIndex)
{
    vkDevice = device;
    uint32TQueueIndex = queueIndex;
    resourceAllocator = allocator;
}

void
VulkanRaytracingBuilderKhr::destroy()
{
    if (resourceAllocator) {
        for (long int i = 0; i < vectorAccelKHR.size(); i++) {
            VulkanAccelerationStructureAllocator::destroyAccelerationStructureResource(
                vkDevice, resourceAllocator, vectorAccelKHR.get(i));
        }
        VulkanAccelerationStructureAllocator::destroyAccelerationStructureResource(
            vkDevice, resourceAllocator, accelKHR);
    }
    vectorAccelKHR.clear();
}

VkAccelerationStructureKHR
VulkanRaytracingBuilderKhr::getAccelerationStructure() const
{
    return accelKHR.accel;
}

VkDeviceAddress
VulkanRaytracingBuilderKhr::getBlasDeviceAddress(uint32_t blasId)
{
    if (!(blasId < static_cast<uint32_t>(vectorAccelKHR.size()))) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    VkAccelerationStructureDeviceAddressInfoKHR addressInfo{
        VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
    addressInfo.accelerationStructure = vectorAccelKHR.get(blasId).accel;
    return vkGetAccelerationStructureDeviceAddressKHR(vkDevice, &addressInfo);
}

void
VulkanRaytracingBuilderKhr::buildBlas(
    const java::ArrayList<VulkanBlasInput> &input,
    VkBuildAccelerationStructureFlagsKHR flags)
{
    VulkanAccelerationStructures::buildBottomLevelAccelerationStructures(
        vkDevice, resourceAllocator, uint32TQueueIndex, input, vectorAccelKHR, flags);
}

void
VulkanRaytracingBuilderKhr::cmdCreateTlas(VkCommandBuffer cmdBuf,
    uint32_t countInstance, VkDeviceAddress instBufferAddr,
    VulkanBufferResource &scratchBuffer, VkBuildAccelerationStructureFlagsKHR flags,
    bool update)
{
    VulkanAccelerationStructures::cmdCreateOrUpdateTopLevelAccelerationStructure(vkDevice, resourceAllocator,
        cmdBuf, countInstance, instBufferAddr, accelKHR, scratchBuffer, flags,
        update);
}
