#ifndef __VULKAN_COMPUTE_RAYTRACING_RENDERER__
#define __VULKAN_COMPUTE_RAYTRACING_RENDERER__

#include "model/GlobalUniforms.h"
#include "model/PushConstantRaster.h"
#include "model/PushConstantRay.h"
#include "model/RaytracingSettings.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Df.h"
#include "vsdk/toolkit/render/vulkan14/descriptorSets/VulkanDescriptorSetBindings.h"

class VulkanComputeSceneRenderer;
class VulkanSpirvReader;

/**
Whitted ray tracing pass of the gpu-compute backend, the counterpart of
`VulkanRaytracingRenderer`: one compute pipeline (`raytraceCompute.comp`,
8x8 workgroups) with a single push descriptor set (`ComputeBindings`:
output storage image, shading data and the software acceleration
structure, written by `cmdRaytrace`) and the same push constants as the rtx
backend, camera included.
*/
class VulkanComputeRaytracingRenderer {
  public:
    /** Same secondary ray depth as the rtx pipeline (recursion depth 16) */
    static const int MAX_SUPPORTED_BOUNCES = 15;
    static const uint32_t WORKGROUP_SIZE = 8;

    VulkanComputeRaytracingRenderer();

    void init(VkDevice device, VkPhysicalDevice physicalDevice);
    /**
    @param outputImageView storage image (VK_IMAGE_LAYOUT_GENERAL)
    @param countersEnabled value of the specialization constant
    `CAS_COUNTERS_ENABLED`: the shader counts its traversal work in the
    counter buffer of the acceleration structure
    */
    bool createPipeline(const VulkanSpirvReader &spirvReader,
        const VulkanComputeSceneRenderer &scene, VkImageView outputImageView,
        bool countersEnabled = false);
    /** Image written from the next `cmdRaytrace` on (after a resize) */
    void setOutputImage(VkImageView outputImageView);
    void cmdRaytrace(VkCommandBuffer cmd, const Vector4Df &clearColor,
        const PushConstantRaster &light, const GlobalUniforms &camera,
        const VkExtent2D &size, const RaytracingSettings &settings);
    int getMaxSupportedBounces() const;
    void destroy();

  private:
    bool checkLimits() const;
    void createDescriptorSetLayout(const VulkanComputeSceneRenderer &scene);

    /** Storage buffer bindings, in the order of `bufferInfos` */
    static const uint32_t BUFFER_BINDING_COUNT = 9;
    static const uint32_t BUFFER_BINDINGS[BUFFER_BINDING_COUNT];

    VkDevice vkDevice;
    VkPhysicalDevice vkPhysicalDevice;
    VulkanDescriptorSetBindings bindings;
    VkDescriptorSetLayout descriptorSetLayout;
    /** Scene buffers: created once, so they are described once */
    VkDescriptorBufferInfo bufferInfos[BUFFER_BINDING_COUNT];
    VkImageView outputImageView;
    VkPipelineLayout pipelineLayout;
    VkPipeline pipeline;
};

#endif
