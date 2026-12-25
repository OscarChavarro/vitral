#ifndef __VULKAN_RAY_TRACING_PIPELINE_BUILDER__
#define __VULKAN_RAY_TRACING_PIPELINE_BUILDER__

#include <cstdint>
#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

/**
Collects shader stages, shader groups, descriptor set layouts and push
constant ranges, and creates a `VK_KHR_ray_tracing_pipeline` pipeline with
its layout.

Shader groups must be added in shader binding table order: the ray
generation group(s) first, then the miss groups, then the hit groups and
last the callable groups (`VulkanShaderBindingTable` assumes this order).
Hit groups are triangle hit groups (closest hit / any hit) or procedural hit
groups (intersection + closest hit / any hit, for AABB geometry).

The builder owns the shader modules given to `addStage` and destroys them in
`destroyShaderModules` (they are not needed after `createPipeline`).
*/
class VulkanRayTracingPipelineBuilder {
  public:
    VulkanRayTracingPipelineBuilder();
    ~VulkanRayTracingPipelineBuilder();

    /** @return the stage index, used to build the groups */
    uint32_t addStage(VkShaderStageFlagBits stage, VkShaderModule module,
        const char *entryPoint = "main");

    /** Ray generation, miss or callable group */
    uint32_t addGeneralGroup(uint32_t stageIndex);
    uint32_t addTrianglesHitGroup(uint32_t closestHitStage,
        uint32_t anyHitStage = VK_SHADER_UNUSED_KHR);
    uint32_t addProceduralHitGroup(uint32_t intersectionStage,
        uint32_t closestHitStage, uint32_t anyHitStage = VK_SHADER_UNUSED_KHR);

    /** Specialization constants of the stages that are already added; the data
    must live until `createPipeline` */
    void setSpecialization(const VkSpecializationInfo *specialization);

    void addDescriptorSetLayout(VkDescriptorSetLayout layout);
    void addPushConstantRange(
        VkShaderStageFlags stages, uint32_t offset, uint32_t size);

    /**
    Requested `maxPipelineRayRecursionDepth`; clamped to [1, device limit]
    when the pipeline is created.
    */
    void setMaxRecursionDepth(uint32_t depth);

    /**
    Creates the pipeline layout and the pipeline. On success the caller owns
    both (destroy them with `vkDestroyPipeline` / `vkDestroyPipelineLayout`).
    */
    bool createPipeline(VkDevice device,
        const VkPhysicalDeviceRayTracingPipelinePropertiesKHR &properties,
        VkPipeline *outPipeline, VkPipelineLayout *outLayout);

    void destroyShaderModules();

    uint32_t getGroupCount() const;
    /** Recursion depth actually used by the last `createPipeline` */
    uint32_t getPipelineRecursionDepth() const;

    static VkPhysicalDeviceRayTracingPipelinePropertiesKHR queryProperties(
        VkPhysicalDevice physicalDevice);

  private:
    VkDevice vkDevice;
    java::ArrayList<VkPipelineShaderStageCreateInfo> stages;
    java::ArrayList<VkRayTracingShaderGroupCreateInfoKHR> groups;
    java::ArrayList<VkDescriptorSetLayout> setLayouts;
    java::ArrayList<VkPushConstantRange> pushConstantRanges;
    uint32_t requestedRecursionDepth;
    uint32_t pipelineRecursionDepth;

    static VkRayTracingShaderGroupCreateInfoKHR makeEmptyGroup(
        VkRayTracingShaderGroupTypeKHR type);
};

#endif
