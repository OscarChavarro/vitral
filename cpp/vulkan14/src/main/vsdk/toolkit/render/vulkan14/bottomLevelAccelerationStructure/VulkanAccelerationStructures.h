#ifndef __VULKAN_ACCELERATION_STRUCTURES__
#define __VULKAN_ACCELERATION_STRUCTURES__
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanAccelKHRResource.h"
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanBlasInput.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4f.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Df.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Df.h"
#include <vulkan/vulkan_core.h>
#include <cstring>
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanAccelerationStructureBuildData.h"
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanAccelerationStructureGeometryInfo.h"
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanBlasBuilder.h"

class VulkanAccelerationStructures {
  public:

    static void
    accelerationStructureBarrier(
        VkCommandBuffer cmd, VkAccessFlags src, VkAccessFlags dst)
    {
        VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
        barrier.srcAccessMask = src;
        barrier.dstAccessMask = dst;
        vkCmdPipelineBarrier(cmd,
            VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
            VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, 0, 1, &barrier,
            0, nullptr, 0, nullptr);
    }

    static void
    transferWriteToAccelerationStructureBuildBarrier(VkCommandBuffer cmd)
    {
        VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
        vkCmdPipelineBarrier(cmd,
            VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
            VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, 0, 1, &barrier,
            0, nullptr, 0, nullptr);
    }

    static VkTransformMatrixKHR
    toTransformMatrixKHR(const Matrix4x4f &matrix)
    {
        VkTransformMatrixKHR outMatrix{};
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 4; ++col) {
                outMatrix.matrix[row][col] = static_cast<float>(matrix.get(row, col));
            }
        }
        return outMatrix;
    }

    static void buildBottomLevelAccelerationStructures(VkDevice device,
        VulkanResourceAllocator *resourceAllocator, uint32_t queueIndex,
        const java::ArrayList<VulkanBlasInput> &input, java::ArrayList<VulkanAccelKHRResource> &blasAccel,
        VkBuildAccelerationStructureFlagsKHR flags =
            VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR);

    static void cmdCreateOrUpdateTopLevelAccelerationStructure(VkDevice device,
        VulkanResourceAllocator *resourceAllocator,
        VkCommandBuffer cmdBuf, uint32_t countInstance,
        VkDeviceAddress instBufferAddr, VulkanAccelKHRResource &accelKHR, VulkanBufferResource &scratchBuffer,
        VkBuildAccelerationStructureFlagsKHR flags, bool update);

};

#endif
