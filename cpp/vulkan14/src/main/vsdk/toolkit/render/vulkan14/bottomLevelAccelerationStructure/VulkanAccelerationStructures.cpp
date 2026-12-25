
#include "vsdk/toolkit/render/vulkan14/common/VulkanUnsignedMath.h"
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanAccelerationStructures.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanAccelerationStructureAllocator.h"
#include "vsdk/toolkit/render/vulkan14/command/VulkanCommandPool.h"
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanScratchSizeInfo.h"
#include "vsdk/toolkit/render/vulkan14/buffer/VulkanBuffers.h"
#include "vsdk/toolkit/render/vulkan14/common/VulkanAlignmentUtils.h"
#include <cstdio>

void
VulkanAccelerationStructures::buildBottomLevelAccelerationStructures(VkDevice device,
    VulkanResourceAllocator *resourceAllocator, uint32_t queueIndex,
    const java::ArrayList<VulkanBlasInput> &input, java::ArrayList<VulkanAccelKHRResource> &blasAccel,
    VkBuildAccelerationStructureFlagsKHR flags)
{
    VulkanCommandPool commandPool;
    commandPool.init(device, queueIndex);

    auto numBlas = static_cast<uint32_t>(input.size());
    java::ArrayList<VulkanAccelerationStructureBuildData> blasBuildData;
    blasAccel.clear();
    for (uint32_t i = 0; i < numBlas; i++) {
        blasBuildData.add(VulkanAccelerationStructureBuildData{});
        blasAccel.add(VulkanAccelKHRResource{});
    }

    for (uint32_t idx = 0; idx < numBlas; idx++) {
        const VulkanBlasInput &in =
            const_cast<java::ArrayList<VulkanBlasInput> &>(input).get(idx);
        blasBuildData.get(idx).vkAccelerationStructureTypeKHR =
            VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
        blasBuildData.get(idx).vectorVkAccelerationStructureGeometryKHR.clear();
        for (long int i = 0;
             i < in.vectorVkAccelerationStructureGeometryKHR.size();
             i++) {
            blasBuildData.get(idx).vectorVkAccelerationStructureGeometryKHR.add(
                in.vectorVkAccelerationStructureGeometryKHR.get(i));
        }
        blasBuildData.get(idx).vectorVkAccelerationStructureBuildRangeInfoKHR.clear();
        for (long int i = 0;
             i < in.vectorVkAccelerationStructureBuildRangeInfoKHR.size();
             i++) {
            blasBuildData.get(idx).vectorVkAccelerationStructureBuildRangeInfoKHR.add(
                in.vectorVkAccelerationStructureBuildRangeInfoKHR.get(i));
        }
        blasBuildData.get(idx).finalizeGeometry(
            device, in.vkBuildAccelerationStructureFlagsKHR | flags);
    }

    VkDeviceSize hintMaxBudget{256000000};
    VulkanBufferResource blasScratchBuffer;

    bool hasCompaction =
        (flags & VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_COMPACTION_BIT_KHR) != 0;

    VulkanBlasBuilder blasBuilder(resourceAllocator, device);
    uint32_t minAlignment = 128;
    VkDeviceSize scratchSize =
        blasBuilder.getScratchSize(hintMaxBudget, blasBuildData, minAlignment);

    blasScratchBuffer = resourceAllocator->createBuffer(
        scratchSize, VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT |
                         VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);

    java::ArrayList<VkDeviceAddress> scratchAddresses;
    blasBuilder.getScratchAddresses(hintMaxBudget, blasBuildData,
        blasScratchBuffer.address, scratchAddresses, minAlignment);

    bool finished = false;
    do {
        {
            VkCommandBuffer cmd = commandPool.createCommandBuffer();
            finished = blasBuilder.cmdCreateParallelBlas(cmd, blasBuildData,
                blasAccel, scratchAddresses, hintMaxBudget);
            commandPool.submitAndWait(cmd);
        }
        if (hasCompaction) {
            VkCommandBuffer cmd = commandPool.createCommandBuffer();
            blasBuilder.cmdCompactBlas(cmd, blasBuildData, blasAccel);
            commandPool.submitAndWait(cmd);
            blasBuilder.destroyNonCompactedBlas();
        }
    } while (!finished);

    resourceAllocator->finalizeAndReleaseStaging();
    resourceAllocator->destroy(blasScratchBuffer);
    commandPool.deinit();
}

void
VulkanAccelerationStructures::cmdCreateOrUpdateTopLevelAccelerationStructure(VkDevice device,
    VulkanResourceAllocator *resourceAllocator, VkCommandBuffer cmdBuf,
    uint32_t countInstance,
    VkDeviceAddress instBufferAddr, VulkanAccelKHRResource &accelKHR, VulkanBufferResource &scratchBuffer,
    VkBuildAccelerationStructureFlagsKHR flags, bool update)
{
    VulkanAccelerationStructureBuildData tlasBuildData;
    tlasBuildData.vkAccelerationStructureTypeKHR =
        VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;

    VulkanAccelerationStructureGeometryInfo geo =
        tlasBuildData.makeInstanceGeometry(countInstance, instBufferAddr);
    tlasBuildData.addGeometry(geo);

    auto tlasSizeInfo = tlasBuildData.finalizeGeometry(device, flags);

    VkDeviceSize scratchSize =
        update ? tlasSizeInfo.updateScratchSize : tlasSizeInfo.buildScratchSize;
    scratchBuffer = resourceAllocator->createBuffer(
        scratchSize, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                         VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);
    VkDeviceAddress scratchAddress =
        VulkanBuffers::getBufferDeviceAddress(device, scratchBuffer.buffer);

    if (update) {
        tlasBuildData.vectorVkAccelerationStructureGeometryKHR.get(0)
            .geometry.instances.data.deviceAddress = instBufferAddr;
        tlasBuildData.cmdUpdateAccelerationStructure(
            cmdBuf, accelKHR.accel, scratchAddress);
    } else {
        VkAccelerationStructureCreateInfoKHR createInfo =
            tlasBuildData.makeCreateInfo();

        accelKHR = VulkanAccelerationStructureAllocator::createAccelerationStructureResource(
            device, resourceAllocator, createInfo);
        tlasBuildData.cmdBuildAccelerationStructure(
            cmdBuf, accelKHR.accel, scratchAddress);
    }
}
