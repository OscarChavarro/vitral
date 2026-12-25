#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanAccelerationStructureBuildData.h"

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

void
VulkanAccelerationStructureBuildData::addGeometry(
    const VkAccelerationStructureGeometryKHR &asGeom,
    const VkAccelerationStructureBuildRangeInfoKHR &offset)
{
    vectorVkAccelerationStructureGeometryKHR.add(asGeom);
    vectorVkAccelerationStructureBuildRangeInfoKHR.add(offset);
}

void
VulkanAccelerationStructureBuildData::addGeometry(
    const VulkanAccelerationStructureGeometryInfo &asGeom)
{
    vectorVkAccelerationStructureGeometryKHR.add(asGeom.vkAccelerationStructureGeometryKHR);
    vectorVkAccelerationStructureBuildRangeInfoKHR.add(asGeom.vkAccelerationStructureBuildRangeInfoKHR);
}

VkAccelerationStructureBuildSizesInfoKHR
VulkanAccelerationStructureBuildData::finalizeGeometry(
    VkDevice device, VkBuildAccelerationStructureFlagsKHR flags)
{
    if (!(vectorVkAccelerationStructureGeometryKHR.size() > 0 && "No geometry added to Build Structure")) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    if (!(vkAccelerationStructureTypeKHR != VK_ACCELERATION_STRUCTURE_TYPE_MAX_ENUM_KHR &&
            "Acceleration Structure Type not set")) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    vkAccelerationStructureBuildGeometryInfoKHR.sType =
        VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
    vkAccelerationStructureBuildGeometryInfoKHR.type = vkAccelerationStructureTypeKHR;
    vkAccelerationStructureBuildGeometryInfoKHR.flags = flags;
    vkAccelerationStructureBuildGeometryInfoKHR.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
    vkAccelerationStructureBuildGeometryInfoKHR.srcAccelerationStructure = VK_NULL_HANDLE;
    vkAccelerationStructureBuildGeometryInfoKHR.dstAccelerationStructure = VK_NULL_HANDLE;
    vkAccelerationStructureBuildGeometryInfoKHR.geometryCount = static_cast<uint32_t>(vectorVkAccelerationStructureGeometryKHR.size());
    vkAccelerationStructureBuildGeometryInfoKHR.pGeometries = ArrayListStorage::data(vectorVkAccelerationStructureGeometryKHR);
    vkAccelerationStructureBuildGeometryInfoKHR.ppGeometries = nullptr;
    vkAccelerationStructureBuildGeometryInfoKHR.scratchData.deviceAddress = 0;

    java::ArrayList<uint32_t> maxPrimCount;
    for (long int i = 0; i < vectorVkAccelerationStructureBuildRangeInfoKHR.size(); ++i) {
        maxPrimCount.add(
            vectorVkAccelerationStructureBuildRangeInfoKHR.get(i).primitiveCount);
    }

    vkGetAccelerationStructureBuildSizesKHR(device,
        VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &vkAccelerationStructureBuildGeometryInfoKHR,
        ArrayListStorage::data(maxPrimCount), &vkAccelerationStructureBuildSizesInfoKHR);

    return vkAccelerationStructureBuildSizesInfoKHR;
}

VkAccelerationStructureCreateInfoKHR
VulkanAccelerationStructureBuildData::makeCreateInfo() const
{
    if (!(vkAccelerationStructureTypeKHR != VK_ACCELERATION_STRUCTURE_TYPE_MAX_ENUM_KHR &&
            "Acceleration Structure Type not set")) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    if (!(vkAccelerationStructureBuildSizesInfoKHR.accelerationStructureSize > 0 &&
            "Acceleration Structure Size not set")) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    VkAccelerationStructureCreateInfoKHR createInfo{
        VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR};
    createInfo.type = vkAccelerationStructureTypeKHR;
    createInfo.size = vkAccelerationStructureBuildSizesInfoKHR.accelerationStructureSize;

    return createInfo;
}

VulkanAccelerationStructureGeometryInfo
VulkanAccelerationStructureBuildData::makeInstanceGeometry(
    size_t numInstances, VkDeviceAddress instanceBufferAddr)
{
    if (!(vkAccelerationStructureTypeKHR == VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR &&
            "Instance geometry can only be used with TLAS")) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    VkAccelerationStructureGeometryInstancesDataKHR geometryInstances{
        VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR};
    geometryInstances.data.deviceAddress = instanceBufferAddr;

    VkAccelerationStructureGeometryKHR geometry{
        VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
    geometry.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    geometry.geometry.instances = geometryInstances;

    VkAccelerationStructureBuildRangeInfoKHR rangeInfo{};
    rangeInfo.primitiveCount = static_cast<uint32_t>(numInstances);

    VulkanAccelerationStructureGeometryInfo result;
    result.vkAccelerationStructureGeometryKHR = geometry;
    result.vkAccelerationStructureBuildRangeInfoKHR = rangeInfo;

    return result;
}

void
VulkanAccelerationStructureBuildData::cmdBuildAccelerationStructure(
    VkCommandBuffer cmd, VkAccelerationStructureKHR accelerationStructure,
    VkDeviceAddress scratchAddress)
{
    if (!(vectorVkAccelerationStructureGeometryKHR.size() == vectorVkAccelerationStructureBuildRangeInfoKHR.size() &&
            "vectorVkAccelerationStructureGeometryKHR.size() != vectorVkAccelerationStructureBuildRangeInfoKHR.size()")) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    if (!(accelerationStructure != VK_NULL_HANDLE &&
            "Acceleration Structure not created, first call "
            "createAccelerationStructure")) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    const VkAccelerationStructureBuildRangeInfoKHR *rangeInfo =
        ArrayListStorage::data(vectorVkAccelerationStructureBuildRangeInfoKHR);

    vkAccelerationStructureBuildGeometryInfoKHR.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
    vkAccelerationStructureBuildGeometryInfoKHR.srcAccelerationStructure = VK_NULL_HANDLE;
    vkAccelerationStructureBuildGeometryInfoKHR.dstAccelerationStructure = accelerationStructure;
    vkAccelerationStructureBuildGeometryInfoKHR.scratchData.deviceAddress = scratchAddress;
    vkAccelerationStructureBuildGeometryInfoKHR.pGeometries = ArrayListStorage::data(vectorVkAccelerationStructureGeometryKHR);

    vkCmdBuildAccelerationStructuresKHR(cmd, 1, &vkAccelerationStructureBuildGeometryInfoKHR, &rangeInfo);

    VulkanAccelerationStructures::accelerationStructureBarrier(cmd,
        VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
        VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR);
}

void
VulkanAccelerationStructureBuildData::cmdUpdateAccelerationStructure(
    VkCommandBuffer cmd, VkAccelerationStructureKHR accelerationStructure,
    VkDeviceAddress scratchAddress)
{
    if (!(vectorVkAccelerationStructureGeometryKHR.size() == vectorVkAccelerationStructureBuildRangeInfoKHR.size() &&
            "vectorVkAccelerationStructureGeometryKHR.size() != vectorVkAccelerationStructureBuildRangeInfoKHR.size()")) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    if (!(accelerationStructure != VK_NULL_HANDLE &&
            "Acceleration Structure not created, first call "
            "createAccelerationStructure")) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    const VkAccelerationStructureBuildRangeInfoKHR *rangeInfo =
        ArrayListStorage::data(vectorVkAccelerationStructureBuildRangeInfoKHR);

    vkAccelerationStructureBuildGeometryInfoKHR.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR;
    vkAccelerationStructureBuildGeometryInfoKHR.srcAccelerationStructure = accelerationStructure;
    vkAccelerationStructureBuildGeometryInfoKHR.dstAccelerationStructure = accelerationStructure;
    vkAccelerationStructureBuildGeometryInfoKHR.scratchData.deviceAddress = scratchAddress;
    vkAccelerationStructureBuildGeometryInfoKHR.pGeometries = ArrayListStorage::data(vectorVkAccelerationStructureGeometryKHR);
    vkCmdBuildAccelerationStructuresKHR(cmd, 1, &vkAccelerationStructureBuildGeometryInfoKHR, &rangeInfo);

    VulkanAccelerationStructures::accelerationStructureBarrier(cmd,
        VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
        VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR);
}
