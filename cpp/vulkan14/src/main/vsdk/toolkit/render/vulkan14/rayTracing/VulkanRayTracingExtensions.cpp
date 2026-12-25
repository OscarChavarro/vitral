#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanRayTracingExtensions.h"

#include <cstdio>
#include "vsdk/toolkit/render/vulkan14/context/VulkanContext.h"

static PFN_vkCmdCopyMemoryIndirectNV pfn_vkCmdCopyMemoryIndirectNV = nullptr;

static PFN_vkCreateAccelerationStructureKHR
    pfn_vkCreateAccelerationStructureKHR = nullptr;
static PFN_vkDestroyAccelerationStructureKHR
    pfn_vkDestroyAccelerationStructureKHR = nullptr;
static PFN_vkGetAccelerationStructureBuildSizesKHR
    pfn_vkGetAccelerationStructureBuildSizesKHR = nullptr;
static PFN_vkGetAccelerationStructureDeviceAddressKHR
    pfn_vkGetAccelerationStructureDeviceAddressKHR = nullptr;
static PFN_vkCmdBuildAccelerationStructuresKHR
    pfn_vkCmdBuildAccelerationStructuresKHR = nullptr;
static PFN_vkCmdWriteAccelerationStructuresPropertiesKHR
    pfn_vkCmdWriteAccelerationStructuresPropertiesKHR = nullptr;
static PFN_vkCmdCopyAccelerationStructureKHR
    pfn_vkCmdCopyAccelerationStructureKHR = nullptr;

static PFN_vkCreateRayTracingPipelinesKHR pfn_vkCreateRayTracingPipelinesKHR =
    nullptr;
static PFN_vkGetRayTracingShaderGroupHandlesKHR
    pfn_vkGetRayTracingShaderGroupHandlesKHR = nullptr;
static PFN_vkCmdTraceRaysKHR pfn_vkCmdTraceRaysKHR = nullptr;

VKAPI_ATTR void VKAPI_CALL
vkCmdCopyMemoryIndirectNV(VkCommandBuffer commandBuffer,
    VkDeviceAddress copyBufferAddress, uint32_t copyCount, uint32_t stride)
{
    if (!(pfn_vkCmdCopyMemoryIndirectNV)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    pfn_vkCmdCopyMemoryIndirectNV(
        commandBuffer, copyBufferAddress, copyCount, stride);
}

VKAPI_ATTR VkResult VKAPI_CALL
vkCreateAccelerationStructureKHR(VkDevice device,
    const VkAccelerationStructureCreateInfoKHR *pCreateInfo,
    const VkAllocationCallbacks *pAllocator,
    VkAccelerationStructureKHR *pAccelerationStructure)
{
    if (!(pfn_vkCreateAccelerationStructureKHR)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    return pfn_vkCreateAccelerationStructureKHR(
        device, pCreateInfo, pAllocator, pAccelerationStructure);
}

VKAPI_ATTR void VKAPI_CALL
vkDestroyAccelerationStructureKHR(VkDevice device,
    VkAccelerationStructureKHR accelerationStructure,
    const VkAllocationCallbacks *pAllocator)
{
    if (!(pfn_vkDestroyAccelerationStructureKHR)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    pfn_vkDestroyAccelerationStructureKHR(
        device, accelerationStructure, pAllocator);
}

VKAPI_ATTR void VKAPI_CALL
vkGetAccelerationStructureBuildSizesKHR(VkDevice device,
    VkAccelerationStructureBuildTypeKHR buildType,
    const VkAccelerationStructureBuildGeometryInfoKHR *pBuildInfo,
    const uint32_t *pMaxPrimitiveCounts,
    VkAccelerationStructureBuildSizesInfoKHR *pSizeInfo)
{
    if (!(pfn_vkGetAccelerationStructureBuildSizesKHR)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    pfn_vkGetAccelerationStructureBuildSizesKHR(
        device, buildType, pBuildInfo, pMaxPrimitiveCounts, pSizeInfo);
}

VKAPI_ATTR VkDeviceAddress VKAPI_CALL
vkGetAccelerationStructureDeviceAddressKHR(
    VkDevice device, const VkAccelerationStructureDeviceAddressInfoKHR *pInfo)
{
    if (!(pfn_vkGetAccelerationStructureDeviceAddressKHR)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    return pfn_vkGetAccelerationStructureDeviceAddressKHR(device, pInfo);
}

VKAPI_ATTR void VKAPI_CALL
vkCmdBuildAccelerationStructuresKHR(VkCommandBuffer commandBuffer,
    uint32_t infoCount,
    const VkAccelerationStructureBuildGeometryInfoKHR *pInfos,
    const VkAccelerationStructureBuildRangeInfoKHR *const *ppBuildRangeInfos)
{
    if (!(pfn_vkCmdBuildAccelerationStructuresKHR)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    pfn_vkCmdBuildAccelerationStructuresKHR(
        commandBuffer, infoCount, pInfos, ppBuildRangeInfos);
}

VKAPI_ATTR void VKAPI_CALL
vkCmdWriteAccelerationStructuresPropertiesKHR(VkCommandBuffer commandBuffer,
    uint32_t accelerationStructureCount,
    const VkAccelerationStructureKHR *pAccelerationStructures,
    VkQueryType queryType, VkQueryPool queryPool, uint32_t firstQuery)
{
    if (!(pfn_vkCmdWriteAccelerationStructuresPropertiesKHR)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    pfn_vkCmdWriteAccelerationStructuresPropertiesKHR(commandBuffer,
        accelerationStructureCount, pAccelerationStructures, queryType,
        queryPool, firstQuery);
}

VKAPI_ATTR void VKAPI_CALL
vkCmdCopyAccelerationStructureKHR(VkCommandBuffer commandBuffer,
    const VkCopyAccelerationStructureInfoKHR *pInfo)
{
    if (!(pfn_vkCmdCopyAccelerationStructureKHR)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    pfn_vkCmdCopyAccelerationStructureKHR(commandBuffer, pInfo);
}

VKAPI_ATTR VkResult VKAPI_CALL
vkCreateRayTracingPipelinesKHR(VkDevice device,
    VkDeferredOperationKHR deferredOperation, VkPipelineCache pipelineCache,
    uint32_t createInfoCount,
    const VkRayTracingPipelineCreateInfoKHR *pCreateInfos,
    const VkAllocationCallbacks *pAllocator, VkPipeline *pPipelines)
{
    if (!(pfn_vkCreateRayTracingPipelinesKHR)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    return pfn_vkCreateRayTracingPipelinesKHR(device, deferredOperation,
        pipelineCache, createInfoCount, pCreateInfos, pAllocator, pPipelines);
}

VKAPI_ATTR VkResult VKAPI_CALL
vkGetRayTracingShaderGroupHandlesKHR(VkDevice device, VkPipeline pipeline,
    uint32_t firstGroup, uint32_t groupCount, size_t dataSize, void *pData)
{
    if (!(pfn_vkGetRayTracingShaderGroupHandlesKHR)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    return pfn_vkGetRayTracingShaderGroupHandlesKHR(
        device, pipeline, firstGroup, groupCount, dataSize, pData);
}

VKAPI_ATTR void VKAPI_CALL
vkCmdTraceRaysKHR(VkCommandBuffer commandBuffer,
    const VkStridedDeviceAddressRegionKHR *pRaygenShaderBindingTable,
    const VkStridedDeviceAddressRegionKHR *pMissShaderBindingTable,
    const VkStridedDeviceAddressRegionKHR *pHitShaderBindingTable,
    const VkStridedDeviceAddressRegionKHR *pCallableShaderBindingTable,
    uint32_t width, uint32_t height, uint32_t depth)
{
    if (!(pfn_vkCmdTraceRaysKHR)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    pfn_vkCmdTraceRaysKHR(commandBuffer, pRaygenShaderBindingTable,
        pMissShaderBindingTable, pHitShaderBindingTable,
        pCallableShaderBindingTable, width, height, depth);
}

bool
VulkanRayTracingExtensions::load(const VulkanContext &context)
{
    // The entry points exist only when their extensions were enabled; a
    // compute or raster device must never call them.
    if (!context.isDeviceExtensionEnabled(
            VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME) &&
        !context.isDeviceExtensionEnabled(
            VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME)) {
        return false;
    }
    load(context.vkDevice, vkGetDeviceProcAddr);
    return true;
}

void
VulkanRayTracingExtensions::load(
    VkDevice device, PFN_vkGetDeviceProcAddr getDeviceProcAddr)
{
    pfn_vkCmdCopyMemoryIndirectNV =
        reinterpret_cast<PFN_vkCmdCopyMemoryIndirectNV>(
            getDeviceProcAddr(device, "vkCmdCopyMemoryIndirectNV"));

    pfn_vkCreateAccelerationStructureKHR =
        reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(
            getDeviceProcAddr(device, "vkCreateAccelerationStructureKHR"));
    pfn_vkDestroyAccelerationStructureKHR =
        reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(
            getDeviceProcAddr(device, "vkDestroyAccelerationStructureKHR"));
    pfn_vkGetAccelerationStructureBuildSizesKHR =
        reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(
            getDeviceProcAddr(
                device, "vkGetAccelerationStructureBuildSizesKHR"));
    pfn_vkGetAccelerationStructureDeviceAddressKHR =
        reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(
            getDeviceProcAddr(
                device, "vkGetAccelerationStructureDeviceAddressKHR"));
    pfn_vkCmdBuildAccelerationStructuresKHR =
        reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(
            getDeviceProcAddr(device, "vkCmdBuildAccelerationStructuresKHR"));
    pfn_vkCmdWriteAccelerationStructuresPropertiesKHR =
        reinterpret_cast<PFN_vkCmdWriteAccelerationStructuresPropertiesKHR>(
            getDeviceProcAddr(
                device, "vkCmdWriteAccelerationStructuresPropertiesKHR"));
    pfn_vkCmdCopyAccelerationStructureKHR =
        reinterpret_cast<PFN_vkCmdCopyAccelerationStructureKHR>(
            getDeviceProcAddr(device, "vkCmdCopyAccelerationStructureKHR"));

    pfn_vkCreateRayTracingPipelinesKHR =
        reinterpret_cast<PFN_vkCreateRayTracingPipelinesKHR>(
            getDeviceProcAddr(device, "vkCreateRayTracingPipelinesKHR"));
    pfn_vkGetRayTracingShaderGroupHandlesKHR =
        reinterpret_cast<PFN_vkGetRayTracingShaderGroupHandlesKHR>(
            getDeviceProcAddr(device, "vkGetRayTracingShaderGroupHandlesKHR"));
    pfn_vkCmdTraceRaysKHR = reinterpret_cast<PFN_vkCmdTraceRaysKHR>(
        getDeviceProcAddr(device, "vkCmdTraceRaysKHR"));
}
