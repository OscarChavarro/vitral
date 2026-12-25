#ifndef __VULKAN_SHADER_BINDING_TABLE__
#define __VULKAN_SHADER_BINDING_TABLE__

#include <cstdint>
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"

class VulkanResourceAllocator;

/**
Shader binding table of a ray tracing pipeline: one host visible buffer with
the group handles laid out in four regions (ray generation, miss, hit,
callable), aligned as the device requires.

The pipeline groups must be in that order (see
`VulkanRayTracingPipelineBuilder`): `raygenCount` ray generation groups, then
`missCount` miss groups, `hitCount` hit groups and `callableCount` callable
groups. Only the first ray generation group is bound by `cmdTraceRays`
(Vulkan traces one ray generation shader per dispatch).
*/
class VulkanShaderBindingTable {
  public:
    VulkanShaderBindingTable();

    bool create(VkDevice device, VulkanResourceAllocator *allocator,
        VkPipeline pipeline,
        const VkPhysicalDeviceRayTracingPipelinePropertiesKHR &properties,
        uint32_t missCount, uint32_t hitCount, uint32_t callableCount = 0,
        uint32_t raygenCount = 1);
    void destroy();

    void cmdTraceRays(VkCommandBuffer cmd, uint32_t width, uint32_t height,
        uint32_t depth = 1) const;

    const VkStridedDeviceAddressRegionKHR &getRaygenRegion() const;
    const VkStridedDeviceAddressRegionKHR &getMissRegion() const;
    const VkStridedDeviceAddressRegionKHR &getHitRegion() const;
    const VkStridedDeviceAddressRegionKHR &getCallableRegion() const;

  private:
    VkDevice vkDevice;
    VulkanResourceAllocator *resourceAllocator;
    VulkanBufferResource buffer;
    VkStridedDeviceAddressRegionKHR raygenRegion;
    VkStridedDeviceAddressRegionKHR missRegion;
    VkStridedDeviceAddressRegionKHR hitRegion;
    VkStridedDeviceAddressRegionKHR callableRegion;
};

#endif
