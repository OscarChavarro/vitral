#ifndef __VULKAN_RAYTRACING_BUILDER_KHR__
#define __VULKAN_RAYTRACING_BUILDER_KHR__

#include <cstdio>
#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/command/VulkanCommandPool.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanAccelerationStructures.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanAccelKHRResource.h"

class VulkanRaytracingBuilderKhr {
  public:

    void setup(const VkDevice &device, VulkanResourceAllocator *allocator,
        uint32_t queueIndex);

    void destroy();

    VkAccelerationStructureKHR getAccelerationStructure() const;

    VkDeviceAddress getBlasDeviceAddress(uint32_t blasId);

    void buildBlas(const java::ArrayList<VulkanBlasInput> &input,
        VkBuildAccelerationStructureFlagsKHR flags =
            VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR);

    template <class T>
    void
    buildTlas(const java::ArrayList<T> &instances,
        VkBuildAccelerationStructureFlagsKHR flags =
            VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR,
        bool update = false)
    {

        if (!(accelKHR.accel == VK_NULL_HANDLE || update)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }
        uint32_t countInstance = static_cast<uint32_t>(instances.size());

        VulkanCommandPool genCmdBuf(vkDevice, uint32TQueueIndex);
        VkCommandBuffer cmd = genCmdBuf.createCommandBuffer();

        VulkanBufferResource instancesBuffer;
        instancesBuffer = resourceAllocator->createBuffer(cmd, instances,
            VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT |
                VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR);
        VkBufferDeviceAddressInfo bufferInfo{
            VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO, nullptr,
            instancesBuffer.buffer};
        VkDeviceAddress instBufferAddr =
            vkGetBufferDeviceAddress(vkDevice, &bufferInfo);

        VulkanAccelerationStructures::transferWriteToAccelerationStructureBuildBarrier(cmd);

        VulkanBufferResource scratchBuffer;
        cmdCreateTlas(
            cmd, countInstance, instBufferAddr, scratchBuffer, flags, update);

        genCmdBuf.submitAndWait(cmd);
        resourceAllocator->finalizeAndReleaseStaging();
        resourceAllocator->destroy(scratchBuffer);
        resourceAllocator->destroy(instancesBuffer);
    }

    void cmdCreateTlas(VkCommandBuffer cmdBuf, uint32_t countInstance,
        VkDeviceAddress instBufferAddr, VulkanBufferResource &scratchBuffer,
        VkBuildAccelerationStructureFlagsKHR flags, bool update);

  protected:
    java::ArrayList<VulkanAccelKHRResource> vectorAccelKHR;
    VulkanAccelKHRResource accelKHR;

    VkDevice vkDevice{VK_NULL_HANDLE};
    uint32_t uint32TQueueIndex{0};
    VulkanResourceAllocator *resourceAllocator{nullptr};
};

#endif
