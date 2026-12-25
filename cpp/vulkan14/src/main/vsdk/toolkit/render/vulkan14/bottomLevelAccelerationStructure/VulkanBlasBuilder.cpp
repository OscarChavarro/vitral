#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanBlasBuilder.h"

#include "vsdk/toolkit/render/vulkan14/common/VulkanUnsignedMath.h"
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanAccelerationStructures.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanAccelerationStructureAllocator.h"
#include "vsdk/toolkit/render/vulkan14/command/VulkanCommandPool.h"
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanScratchSizeInfo.h"
#include "vsdk/toolkit/render/vulkan14/buffer/VulkanBuffers.h"
#include "vsdk/toolkit/render/vulkan14/common/VulkanAlignmentUtils.h"
#include <cstdio>
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

VulkanBlasBuilder::VulkanBlasBuilder(VulkanResourceAllocator *allocator, VkDevice device)
    : vkDevice(device), resourceAllocator(allocator)
{
}

VulkanBlasBuilder::~VulkanBlasBuilder() { destroy(); }

void
VulkanBlasBuilder::createQueryPool(uint32_t maxBlasCount)
{
    VkQueryPoolCreateInfo qpci = {VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    qpci.queryType = VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR;
    qpci.queryCount = maxBlasCount;
    vkCreateQueryPool(vkDevice, &qpci, nullptr, &vkQueryPool);
}

bool
VulkanBlasBuilder::cmdCreateParallelBlas(VkCommandBuffer cmd,
    java::ArrayList<VulkanAccelerationStructureBuildData> &blasBuildData,
    java::ArrayList<VulkanAccelKHRResource> &blasAccel,
    const java::ArrayList<VkDeviceAddress> &scratchAddress,
    VkDeviceSize hintMaxBudget)
{
    initializeQueryPoolIfNeeded(blasBuildData);

    VkDeviceSize processBudget = 0;
    uint32_t currentQueryIdx = uint32TCurrentQueryIdx;

    while (uint32TCurrentBlasIdx < blasBuildData.size() &&
           processBudget < hintMaxBudget) {

        processBudget +=
            buildAccelerationStructures(cmd, blasBuildData, blasAccel,
                scratchAddress, hintMaxBudget, processBudget, currentQueryIdx);
    }

    return uint32TCurrentBlasIdx >= blasBuildData.size();
}

void
VulkanBlasBuilder::initializeQueryPoolIfNeeded(
    const java::ArrayList<VulkanAccelerationStructureBuildData> &blasBuildData)
{
    if (!vkQueryPool) {
        for (long int i = 0; i < blasBuildData.size(); i++) {
            const auto &blas =
                const_cast<java::ArrayList<VulkanAccelerationStructureBuildData> &>(
                    blasBuildData).get(i);
            if (blas.hasCompactFlag()) {
                createQueryPool(static_cast<uint32_t>(blasBuildData.size()));
                break;
            }
        }
    }
    if (vkQueryPool) {
        vkResetQueryPool(vkDevice, vkQueryPool, 0,
            static_cast<uint32_t>(blasBuildData.size()));
    }
}

VkDeviceSize
VulkanBlasBuilder::buildAccelerationStructures(VkCommandBuffer cmd,
    java::ArrayList<VulkanAccelerationStructureBuildData> &blasBuildData,
    java::ArrayList<VulkanAccelKHRResource> &blasAccel,
    const java::ArrayList<VkDeviceAddress> &scratchAddress,
    VkDeviceSize hintMaxBudget, VkDeviceSize currentBudget,
    uint32_t &currentQueryIdx)
{

    java::ArrayList<VkAccelerationStructureBuildGeometryInfoKHR> collectedBuildInfo;
    java::ArrayList<VkAccelerationStructureKHR> collectedAccel;
    java::ArrayList<VkAccelerationStructureBuildRangeInfoKHR *> collectedRangeInfo;

    VkDeviceSize budgetUsed = 0;

    while (collectedBuildInfo.size() < scratchAddress.size() &&
           currentBudget + budgetUsed < hintMaxBudget &&
           uint32TCurrentBlasIdx < blasBuildData.size()) {
        auto &data = blasBuildData.get(uint32TCurrentBlasIdx);
        VkAccelerationStructureCreateInfoKHR createInfo = data.makeCreateInfo();

        blasAccel.get(uint32TCurrentBlasIdx) = VulkanAccelerationStructureAllocator::createAccelerationStructureResource(
            vkDevice, resourceAllocator, createInfo);
        collectedAccel.add(blasAccel.get(uint32TCurrentBlasIdx).accel);

        data.vkAccelerationStructureBuildGeometryInfoKHR.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
        data.vkAccelerationStructureBuildGeometryInfoKHR.srcAccelerationStructure = VK_NULL_HANDLE;
        data.vkAccelerationStructureBuildGeometryInfoKHR.dstAccelerationStructure =
            blasAccel.get(uint32TCurrentBlasIdx).accel;
        data.vkAccelerationStructureBuildGeometryInfoKHR.scratchData.deviceAddress =
            scratchAddress.get(uint32TCurrentBlasIdx % scratchAddress.size());
        data.vkAccelerationStructureBuildGeometryInfoKHR.pGeometries = ArrayListStorage::data(data.vectorVkAccelerationStructureGeometryKHR);
        collectedBuildInfo.add(data.vkAccelerationStructureBuildGeometryInfoKHR);
        collectedRangeInfo.add(ArrayListStorage::data(data.vectorVkAccelerationStructureBuildRangeInfoKHR));

        budgetUsed += data.vkAccelerationStructureBuildSizesInfoKHR.accelerationStructureSize;
        uint32TCurrentBlasIdx++;
    }

    vkCmdBuildAccelerationStructuresKHR(cmd,
        static_cast<uint32_t>(collectedBuildInfo.size()),
        ArrayListStorage::data(collectedBuildInfo), ArrayListStorage::data(collectedRangeInfo));

    VulkanAccelerationStructures::accelerationStructureBarrier(cmd,
        VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
        VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR);

    if (vkQueryPool) {
        vkCmdWriteAccelerationStructuresPropertiesKHR(cmd,
            static_cast<uint32_t>(collectedAccel.size()), ArrayListStorage::data(collectedAccel),
            VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR,
            vkQueryPool, currentQueryIdx);
        currentQueryIdx += static_cast<uint32_t>(collectedAccel.size());
    }

    return budgetUsed;
}

void
VulkanBlasBuilder::cmdCompactBlas(VkCommandBuffer cmd,
    java::ArrayList<VulkanAccelerationStructureBuildData> &blasBuildData,
    java::ArrayList<VulkanAccelKHRResource> &blasAccel)
{

    uint32_t queryCtn = uint32TCurrentBlasIdx - uint32TCurrentQueryIdx;

    if (vkQueryPool == VK_NULL_HANDLE || queryCtn == 0) {
        return;
    }

    java::ArrayList<VkDeviceSize> compactSizes;
    for (uint32_t i = 0; i < queryCtn; i++) {
        compactSizes.add(0);
    }
    vkGetQueryPoolResults(vkDevice, vkQueryPool, uint32TCurrentQueryIdx,
        (uint32_t)compactSizes.size(),
        compactSizes.size() * sizeof(VkDeviceSize), ArrayListStorage::data(compactSizes),
        sizeof(VkDeviceSize), VK_QUERY_RESULT_WAIT_BIT);

    for (size_t i = uint32TCurrentQueryIdx; i < uint32TCurrentBlasIdx; i++) {
        size_t idx = i - uint32TCurrentQueryIdx;
        VkDeviceSize compactSize = compactSizes.get(idx);
        if (compactSize > 0) {
            blasBuildData.get(i).vkAccelerationStructureBuildSizesInfoKHR.accelerationStructureSize = compactSize;
            vectorAccelKHRCleanupBlas.add(blasAccel.get(i));

            VkAccelerationStructureCreateInfoKHR asCreateInfo{
                VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR};
            asCreateInfo.size = compactSize;
            asCreateInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
            blasAccel.get(i) = VulkanAccelerationStructureAllocator::createAccelerationStructureResource(
                vkDevice, resourceAllocator, asCreateInfo);

            VkCopyAccelerationStructureInfoKHR copyInfo{
                VK_STRUCTURE_TYPE_COPY_ACCELERATION_STRUCTURE_INFO_KHR};
            copyInfo.src = blasBuildData.get(i).vkAccelerationStructureBuildGeometryInfoKHR.dstAccelerationStructure;
            copyInfo.dst = blasAccel.get(i).accel;
            copyInfo.mode = VK_COPY_ACCELERATION_STRUCTURE_MODE_COMPACT_KHR;
            vkCmdCopyAccelerationStructureKHR(cmd, &copyInfo);

            blasBuildData.get(i).vkAccelerationStructureBuildGeometryInfoKHR.dstAccelerationStructure =
                blasAccel.get(i).accel;
        }
    }

    uint32TCurrentQueryIdx = uint32TCurrentBlasIdx;
}

void
VulkanBlasBuilder::destroyNonCompactedBlas()
{
    for (long int i = 0; i < vectorAccelKHRCleanupBlas.size(); i++) {
        VulkanAccelerationStructureAllocator::destroyAccelerationStructureResource(
            vkDevice, resourceAllocator, vectorAccelKHRCleanupBlas.get(i));
    }
    vectorAccelKHRCleanupBlas.clear();
}

void
VulkanBlasBuilder::destroyQueryPool()
{
    if (vkQueryPool) {
        vkDestroyQueryPool(vkDevice, vkQueryPool, nullptr);
        vkQueryPool = VK_NULL_HANDLE;
    }
}

void
VulkanBlasBuilder::destroy()
{
    destroyQueryPool();
    destroyNonCompactedBlas();
}

VkDeviceSize
VulkanBlasBuilder::getScratchSize(VkDeviceSize hintMaxBudget,
    const java::ArrayList<VulkanAccelerationStructureBuildData> &buildData,
    uint32_t minAlignment) const
{
    VulkanScratchSizeInfo vkAccelerationStructureBuildSizesInfoKHR =
        calculateScratchAlignedSizes(buildData, minAlignment);
    VkDeviceSize maxScratch = vkAccelerationStructureBuildSizesInfoKHR.maxScratch;
    VkDeviceSize totalScratch = vkAccelerationStructureBuildSizesInfoKHR.totalScratch;

    if (totalScratch < hintMaxBudget) {
        return totalScratch;
    }

    uint64_t numScratch = VulkanUnsignedMath::max(uint64_t(1), hintMaxBudget / maxScratch);
    numScratch = VulkanUnsignedMath::min(numScratch, static_cast<uint64_t>(buildData.size()));
    return numScratch * maxScratch;
}

void
VulkanBlasBuilder::getScratchAddresses(VkDeviceSize hintMaxBudget,
    const java::ArrayList<VulkanAccelerationStructureBuildData> &buildData,
    VkDeviceAddress scratchBufferAddress,
    java::ArrayList<VkDeviceAddress> &scratchAddresses, uint32_t minAlignment)
{
    VulkanScratchSizeInfo vkAccelerationStructureBuildSizesInfoKHR =
        calculateScratchAlignedSizes(buildData, minAlignment);
    VkDeviceSize maxScratch = vkAccelerationStructureBuildSizesInfoKHR.maxScratch;
    VkDeviceSize totalScratch = vkAccelerationStructureBuildSizesInfoKHR.totalScratch;

    if (totalScratch < hintMaxBudget) {
        VkDeviceAddress address = {};
        for (long int i = 0; i < buildData.size(); i++) {
            const auto &vkAccelerationStructureBuildGeometryInfoKHR =
                const_cast<java::ArrayList<VulkanAccelerationStructureBuildData> &>(
                    buildData).get(i);
            scratchAddresses.add(scratchBufferAddress + address);
            VkDeviceSize alignedSize = VulkanAlignmentUtils::alignUp(
                vkAccelerationStructureBuildGeometryInfoKHR.vkAccelerationStructureBuildSizesInfoKHR.buildScratchSize, minAlignment);
            address += alignedSize;
        }
    }

    else {

        uint64_t numScratch = VulkanUnsignedMath::max(uint64_t(1), hintMaxBudget / maxScratch);
        numScratch =
            VulkanUnsignedMath::min(numScratch, static_cast<uint64_t>(buildData.size()));

        VkDeviceAddress address = {};
        for (uint64_t i = 0; i < numScratch; i++) {
            scratchAddresses.add(scratchBufferAddress + address);
            address += maxScratch;
        }
    }
}
