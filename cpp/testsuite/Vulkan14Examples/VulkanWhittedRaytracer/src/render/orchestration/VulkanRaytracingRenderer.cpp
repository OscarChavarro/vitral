#include <cstdio>
#include "java/util/ArrayList.txx"

#include "render/common/PushConstantRayBuilder.h"
#include "render/common/RtxBindings.h"
#include "render/orchestration/VulkanRaytracingRenderer.h"
#include "render/scene/VulkanObjectInstanceRenderer.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanRayTracingPipelineBuilder.h"
#include "vsdk/toolkit/render/vulkan14/shader/VulkanSpirvReader.h"

/** Primary rays plus up to 15 secondary bounces */
static const uint32_t REQUESTED_RECURSION_DEPTH = 16;
static const uint32_t MISS_GROUP_COUNT = 2;
static const uint32_t HIT_GROUP_COUNT = 2;
static const VkShaderStageFlags PUSH_CONSTANT_STAGES =
    VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR |
    VK_SHADER_STAGE_MISS_BIT_KHR;

VulkanRaytracingRenderer::VulkanRaytracingRenderer()
    : vkDevice(VK_NULL_HANDLE), vkPhysicalDevice(VK_NULL_HANDLE),
      resourceAllocator(nullptr), descriptorSetLayout(VK_NULL_HANDLE),
      outputImageView(VK_NULL_HANDLE), pipelineLayout(VK_NULL_HANDLE),
      pipeline(VK_NULL_HANDLE),
      maxSupportedBounces(0)
{
    properties = VkPhysicalDeviceRayTracingPipelinePropertiesKHR{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR};
}

void
VulkanRaytracingRenderer::init(VkDevice device, VkPhysicalDevice physicalDevice,
    uint32_t queueFamilyIndex, VulkanResourceAllocator *allocator)
{
    vkDevice = device;
    vkPhysicalDevice = physicalDevice;
    resourceAllocator = allocator;
    properties = VulkanRayTracingPipelineBuilder::queryProperties(physicalDevice);
    raytracingBuilder.setup(vkDevice, resourceAllocator, queueFamilyIndex);
}

void
VulkanRaytracingRenderer::createAccelerationStructures(
    const Scene &scene, const java::ArrayList<VulkanBlasInput> &blasInputs)
{
    raytracingBuilder.buildBlas(
        blasInputs, VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR);
    java::ArrayList<VulkanTlasInstance> instances;
    VulkanObjectInstanceRenderer::toTlasInstances(scene, instances);
    tlasBuilder.createTopLevelAS(instances, raytracingBuilder, false);
}

void
VulkanRaytracingRenderer::updateTopLevelAS(const Scene &scene)
{
    java::ArrayList<VulkanTlasInstance> instances;
    VulkanObjectInstanceRenderer::toTlasInstances(scene, instances);
    tlasBuilder.createTopLevelAS(instances, raytracingBuilder, true);
}

void
VulkanRaytracingRenderer::createDescriptorSetLayout()
{
    bindings.addBinding(RtxBindings::eTlas,
        VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1,
        VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR);
    bindings.addBinding(RtxBindings::eOutImage,
        VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_RAYGEN_BIT_KHR);
    descriptorSetLayout = bindings.createPushLayout(vkDevice);
}

void
VulkanRaytracingRenderer::setOutputImage(VkImageView inOutputImageView)
{
    outputImageView = inOutputImageView;
}

bool
VulkanRaytracingRenderer::createPipeline(const VulkanSpirvReader &spirvReader,
    VkDescriptorSetLayout sceneSetLayout, VkImageView inOutputImageView)
{
    createDescriptorSetLayout();
    setOutputImage(inOutputImageView);

    VulkanRayTracingPipelineBuilder builder;
    const uint32_t raygen = builder.addStage(VK_SHADER_STAGE_RAYGEN_BIT_KHR,
        spirvReader.createShaderModule(vkDevice, "raytrace.rgen.spv"));
    const uint32_t miss = builder.addStage(VK_SHADER_STAGE_MISS_BIT_KHR,
        spirvReader.createShaderModule(vkDevice, "raytrace.rmiss.spv"));
    const uint32_t shadowMiss = builder.addStage(VK_SHADER_STAGE_MISS_BIT_KHR,
        spirvReader.createShaderModule(vkDevice, "raytraceShadow.rmiss.spv"));
    const uint32_t opaqueHit = builder.addStage(
        VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR,
        spirvReader.createShaderModule(vkDevice, "raytrace.rchit.spv"));
    const uint32_t glassHit = builder.addStage(
        VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR,
        spirvReader.createShaderModule(vkDevice, "raytraceGlass.rchit.spv"));

    // Group order is the shader binding table layout: ray generation, miss
    // (primary, shadow), hit (opaque, glass = `sbtRecordOffset` 1).
    builder.addGeneralGroup(raygen);
    builder.addGeneralGroup(miss);
    builder.addGeneralGroup(shadowMiss);
    builder.addTrianglesHitGroup(opaqueHit);
    builder.addTrianglesHitGroup(glassHit);
    builder.addDescriptorSetLayout(descriptorSetLayout);
    builder.addDescriptorSetLayout(sceneSetLayout);
    builder.addPushConstantRange(
        PUSH_CONSTANT_STAGES, 0, sizeof(PushConstantRay));
    builder.setMaxRecursionDepth(REQUESTED_RECURSION_DEPTH);

    const bool created =
        builder.createPipeline(vkDevice, properties, &pipeline, &pipelineLayout);
    builder.destroyShaderModules();
    if (!created) {
        fprintf(stderr, "Ray tracing pipeline creation failed\n");
        return false;
    }
    maxSupportedBounces =
        static_cast<int>(builder.getPipelineRecursionDepth()) - 1;
    if (maxSupportedBounces < 0) {
        maxSupportedBounces = 0;
    }

    if (!shaderBindingTable.create(vkDevice, resourceAllocator, pipeline,
            properties, MISS_GROUP_COUNT, HIT_GROUP_COUNT)) {
        fprintf(stderr, "Shader binding table creation failed\n");
        return false;
    }
    return true;
}

void
VulkanRaytracingRenderer::cmdRaytrace(VkCommandBuffer cmd,
    const Vector4Df &clearColor, const PushConstantRaster &light,
    const GlobalUniforms &camera, VkDescriptorSet sceneSet,
    const VkExtent2D &size, const RaytracingSettings &settings)
{
    const PushConstantRay pushConstant = PushConstantRayBuilder::build(
        clearColor, light, camera, settings, maxSupportedBounces);

    // Set 0 is pushed: the current TLAS and output image, no descriptor set
    VkAccelerationStructureKHR tlas =
        tlasBuilder.getAccelerationStructure(raytracingBuilder);
    VkWriteDescriptorSetAccelerationStructureKHR tlasInfo{
        VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR};
    tlasInfo.accelerationStructureCount = 1;
    tlasInfo.pAccelerationStructures = &tlas;
    const VkDescriptorImageInfo imageInfo{
        VK_NULL_HANDLE, outputImageView, VK_IMAGE_LAYOUT_GENERAL};
    const VkWriteDescriptorSet writes[2] = {
        bindings.makeWrite(VK_NULL_HANDLE, RtxBindings::eTlas, &tlasInfo),
        bindings.makeWrite(VK_NULL_HANDLE, RtxBindings::eOutImage, &imageInfo)};

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipeline);
    vkCmdPushDescriptorSet(cmd, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR,
        pipelineLayout, 0, 2, writes);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR,
        pipelineLayout, 1, 1, &sceneSet, 0, nullptr);
    vkCmdPushConstants(cmd, pipelineLayout, PUSH_CONSTANT_STAGES, 0,
        sizeof(PushConstantRay), &pushConstant);
    shaderBindingTable.cmdTraceRays(cmd, size.width, size.height);
}

int
VulkanRaytracingRenderer::getMaxSupportedBounces() const
{
    return maxSupportedBounces;
}

void
VulkanRaytracingRenderer::destroy()
{
    if (vkDevice == VK_NULL_HANDLE) {
        return;
    }
    tlasBuilder.reset();
    raytracingBuilder.destroy();
    shaderBindingTable.destroy();
    vkDestroyPipeline(vkDevice, pipeline, nullptr);
    vkDestroyPipelineLayout(vkDevice, pipelineLayout, nullptr);
    vkDestroyDescriptorSetLayout(vkDevice, descriptorSetLayout, nullptr);
    pipeline = VK_NULL_HANDLE;
    pipelineLayout = VK_NULL_HANDLE;
    descriptorSetLayout = VK_NULL_HANDLE;
    outputImageView = VK_NULL_HANDLE;
    vkDevice = VK_NULL_HANDLE;
}
