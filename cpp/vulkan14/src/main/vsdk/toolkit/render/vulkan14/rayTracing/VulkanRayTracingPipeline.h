#ifndef __VULKAN_RAY_TRACING_PIPELINE__
#define __VULKAN_RAY_TRACING_PIPELINE__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/descriptorSets/VulkanDescriptorSetBindings.h"
#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanRayTracingPipelineBuilder.h"
#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanShaderBindingTable.h"

class VulkanResourceAllocator;
class VulkanSpirvReader;

/**
A pipeline of `VK_KHR_ray_tracing_pipeline` whose rays trace no other rays,
used as `VulkanComputePipeline`: bindings and specialization constants, then
the shaders, then `create`. All its stages see the same bindings, constants
and push constants.

The groups are numbered in the order in which they are added: miss shaders
first, hit groups later.
*/
class VulkanRayTracingPipeline {
  private:
    VkDevice vkDevice;
    VkDescriptorSetLayout descriptorSetLayout;
    VkPipelineLayout pipelineLayout;
    VkPipeline pipeline;
    uint32_t pushConstantSize;
    uint32_t missCount;
    uint32_t hitCount;
    bool shadersLoaded;
    VulkanDescriptorSetBindings bindings;
    VulkanRayTracingPipelineBuilder builder;
    VulkanShaderBindingTable shaderBindingTable;
    java::ArrayList<VkSpecializationMapEntry> specializationEntries;
    java::ArrayList<uint32_t> specializationValues;

    uint32_t loadStage(
        const VulkanSpirvReader &reader, VkShaderStageFlagBits stage, const java::String &file);

    VulkanRayTracingPipeline(const VulkanRayTracingPipeline &);
    VulkanRayTracingPipeline &operator=(const VulkanRayTracingPipeline &);

  public:
    static const VkShaderStageFlags STAGES = VK_SHADER_STAGE_RAYGEN_BIT_KHR |
        VK_SHADER_STAGE_MISS_BIT_KHR | VK_SHADER_STAGE_INTERSECTION_BIT_KHR |
        VK_SHADER_STAGE_ANY_HIT_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR;

    VulkanRayTracingPipeline();
    ~VulkanRayTracingPipeline();

    VulkanDescriptorSetBindings &getBindings();
    void addSpecializationConstant(uint32_t id, uint32_t value);

    /** Begins the list of shaders */
    void setRayGeneration(VkDevice device, const VulkanSpirvReader &reader, const java::String &file);
    void addMiss(const VulkanSpirvReader &reader, const java::String &file);
    /** @param intersection empty for triangles */
    void addHitGroup(const VulkanSpirvReader &reader, const java::String &intersection,
        const java::String &closestHit, const java::String &anyHit);

    bool create(VkPhysicalDevice physicalDevice, VulkanResourceAllocator *allocator,
        uint32_t inPushConstantSize);

    /**
    Binds the pipeline and its resources.
    @param buffers of the first bindings
    @param accelerationStructure of the binding after those
    */
    void cmdBind(VkCommandBuffer cmd, const java::ArrayList<VkDescriptorBufferInfo> &buffers,
        VkAccelerationStructureKHR accelerationStructure) const;
    void cmdPushConstants(VkCommandBuffer cmd, const void *values) const;
    void cmdTraceRays(VkCommandBuffer cmd, uint32_t width, uint32_t height) const;
    void destroy();
    /** `destroy`, and forgets the bindings, the constants and the shaders */
    void reset();
};

#endif
