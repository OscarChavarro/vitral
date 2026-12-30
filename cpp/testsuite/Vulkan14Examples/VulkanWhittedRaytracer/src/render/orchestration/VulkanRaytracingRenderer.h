#ifndef __VULKAN_RAYTRACING_RENDERER__
#define __VULKAN_RAYTRACING_RENDERER__

#include "java/util/ArrayList.h"

#include "model/GlobalUniforms.h"
#include "model/PushConstantRaster.h"
#include "model/PushConstantRay.h"
#include "model/RaytracingSettings.h"
#include "model/Scene.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Df.h"
#include "vsdk/toolkit/render/vulkan14/descriptorSets/VulkanDescriptorSetBindings.h"
#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanRaytracingBuilderKhr.h"
#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanShaderBindingTable.h"
#include "vsdk/toolkit/render/vulkan14/topLevelAccelerationStructure/VulkanTopLevelAccelerationStructureBuilder.h"

class VulkanResourceAllocator;
class VulkanSpirvReader;

/**
Whitted ray tracing pass: acceleration structures of the scene, the ray
tracing pipeline (`raytrace.rgen`, primary / shadow miss, opaque and glass
closest hit) with its shader binding table. Set 0 (TLAS and output storage
image) is a push descriptor set written by `cmdRaytrace`; set 1 is the scene
set of `VulkanSceneRenderer`. The camera goes in the push constants.
*/
class VulkanRaytracingRenderer {
  public:
    VulkanRaytracingRenderer();

    void init(VkDevice device, VkPhysicalDevice physicalDevice,
        uint32_t queueFamilyIndex, VulkanResourceAllocator *allocator);
    void createAccelerationStructures(
        const Scene &scene, const java::ArrayList<VulkanBlasInput> &blasInputs);
    /** Refits the TLAS after an instance transform changed */
    void updateTopLevelAS(const Scene &scene);
    /**
    @param outputImageView storage image (VK_IMAGE_LAYOUT_GENERAL) written
    by the ray generation shader
    */
    bool createPipeline(const VulkanSpirvReader &spirvReader,
        VkDescriptorSetLayout sceneSetLayout, VkImageView outputImageView);
    /** Image written from the next `cmdRaytrace` on (after a resize) */
    void setOutputImage(VkImageView outputImageView);
    void cmdRaytrace(VkCommandBuffer cmd, const Vector4Df &clearColor,
        const PushConstantRaster &light, const GlobalUniforms &camera,
        VkDescriptorSet sceneSet, const VkExtent2D &size,
        const RaytracingSettings &settings);
    /** Bounces allowed by the pipeline recursion depth */
    int getMaxSupportedBounces() const;
    void destroy();

  private:
    void createDescriptorSetLayout();

    VkDevice vkDevice;
    VkPhysicalDevice vkPhysicalDevice;
    VulkanResourceAllocator *resourceAllocator;

    VkPhysicalDeviceRayTracingPipelinePropertiesKHR properties;
    VulkanRaytracingBuilderKhr raytracingBuilder;
    VulkanTopLevelAccelerationStructureBuilder tlasBuilder;
    VulkanDescriptorSetBindings bindings;
    VkDescriptorSetLayout descriptorSetLayout;
    VkImageView outputImageView;
    VkPipelineLayout pipelineLayout;
    VkPipeline pipeline;
    VulkanShaderBindingTable shaderBindingTable;
    int maxSupportedBounces;
};

#endif
