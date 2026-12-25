#include <cstdio>
#include "java/util/ArrayList.txx"

#include "render/common/ComputeBindings.h"
#include "render/common/PushConstantRayBuilder.h"
#include "render/orchestration/VulkanComputeRaytracingRenderer.h"
#include "render/scene/VulkanComputeSceneRenderer.h"
#include "vsdk/toolkit/render/vulkan14/shader/VulkanSpirvReader.h"

const uint32_t VulkanComputeRaytracingRenderer::BUFFER_BINDINGS[] = {
    eComputeVertices, eComputeTriangles, eComputeMaterials, eComputeMeshes,
    eCasBlasNodes, eCasTriangles, eCasTlasNodes, eCasInstances, eCasCounters};

VulkanComputeRaytracingRenderer::VulkanComputeRaytracingRenderer()
    : vkDevice(VK_NULL_HANDLE), vkPhysicalDevice(VK_NULL_HANDLE),
      descriptorSetLayout(VK_NULL_HANDLE), bufferInfos{},
      outputImageView(VK_NULL_HANDLE), pipelineLayout(VK_NULL_HANDLE),
      pipeline(VK_NULL_HANDLE)
{
}

void
VulkanComputeRaytracingRenderer::init(
    VkDevice device, VkPhysicalDevice physicalDevice)
{
    vkDevice = device;
    vkPhysicalDevice = physicalDevice;
}

bool
VulkanComputeRaytracingRenderer::checkLimits() const
{
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(vkPhysicalDevice, &properties);
    const VkPhysicalDeviceLimits &limits = properties.limits;
    if (limits.maxComputeWorkGroupInvocations < WORKGROUP_SIZE * WORKGROUP_SIZE ||
        limits.maxComputeWorkGroupSize[0] < WORKGROUP_SIZE ||
        limits.maxComputeWorkGroupSize[1] < WORKGROUP_SIZE) {
        fprintf(stderr,
            "Compute workgroups of %ux%u are not supported (max %u invocations, "
            "size %ux%u)\n",
            WORKGROUP_SIZE, WORKGROUP_SIZE, limits.maxComputeWorkGroupInvocations,
            limits.maxComputeWorkGroupSize[0], limits.maxComputeWorkGroupSize[1]);
        return false;
    }
    return true;
}

void
VulkanComputeRaytracingRenderer::createDescriptorSetLayout(
    const VulkanComputeSceneRenderer &scene)
{
    const VkShaderStageFlags stage = VK_SHADER_STAGE_COMPUTE_BIT;
    bindings.addBinding(eComputeOutImage, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, stage);
    for (uint32_t i = 0; i < BUFFER_BINDING_COUNT; i++) {
        bindings.addBinding(
            BUFFER_BINDINGS[i], VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, stage);
    }
    descriptorSetLayout = bindings.createPushLayout(vkDevice);

    const VulkanComputeAccelerationStructure &cas =
        scene.getAccelerationStructure();
    bufferInfos[0] = scene.getVertexBuffer();
    bufferInfos[1] = scene.getTriangleBuffer();
    bufferInfos[2] = scene.getMaterialBuffer();
    bufferInfos[3] = scene.getMeshBuffer();
    bufferInfos[4] = cas.getBlasNodeBuffer();
    bufferInfos[5] = cas.getTriangleBuffer();
    bufferInfos[6] = cas.getTlasNodeBuffer();
    bufferInfos[7] = cas.getInstanceBuffer();
    bufferInfos[8] = cas.getCounterBuffer();
}

void
VulkanComputeRaytracingRenderer::setOutputImage(VkImageView inOutputImageView)
{
    outputImageView = inOutputImageView;
}

bool
VulkanComputeRaytracingRenderer::createPipeline(
    const VulkanSpirvReader &spirvReader, const VulkanComputeSceneRenderer &scene,
    VkImageView inOutputImageView, bool countersEnabled)
{
    if (!checkLimits()) {
        return false;
    }
    createDescriptorSetLayout(scene);
    setOutputImage(inOutputImageView);

    VkPushConstantRange pushConstantRange;
    pushConstantRange.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    pushConstantRange.offset = 0;
    pushConstantRange.size = sizeof(PushConstantRay);
    VkPipelineLayoutCreateInfo layoutInfo{
        VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    layoutInfo.setLayoutCount = 1;
    layoutInfo.pSetLayouts = &descriptorSetLayout;
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges = &pushConstantRange;
    if (vkCreatePipelineLayout(vkDevice, &layoutInfo, nullptr, &pipelineLayout) !=
        VK_SUCCESS) {
        fprintf(stderr, "Compute pipeline layout creation failed\n");
        return false;
    }

    VkShaderModule module =
        spirvReader.createShaderModule(vkDevice, "raytraceCompute.comp.spv");
    if (module == VK_NULL_HANDLE) {
        fprintf(stderr, "Cannot load raytraceCompute.comp.spv\n");
        return false;
    }
    VkComputePipelineCreateInfo pipelineInfo{
        VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    pipelineInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    pipelineInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    pipelineInfo.stage.module = module;
    pipelineInfo.stage.pName = "main";
    // CAS_COUNTERS_ENABLED (constant_id 0): disabled, the counting code is
    // removed by the driver.
    const VkBool32 countersValue = countersEnabled ? VK_TRUE : VK_FALSE;
    VkSpecializationMapEntry countersEntry;
    countersEntry.constantID = 0;
    countersEntry.offset = 0;
    countersEntry.size = sizeof(VkBool32);
    VkSpecializationInfo specialization;
    specialization.mapEntryCount = 1;
    specialization.pMapEntries = &countersEntry;
    specialization.dataSize = sizeof(VkBool32);
    specialization.pData = &countersValue;
    pipelineInfo.stage.pSpecializationInfo = &specialization;
    pipelineInfo.layout = pipelineLayout;
    const VkResult result = vkCreateComputePipelines(
        vkDevice, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);
    vkDestroyShaderModule(vkDevice, module, nullptr);
    if (result != VK_SUCCESS) {
        fprintf(stderr, "Compute ray tracing pipeline creation failed\n");
        return false;
    }
    return true;
}

void
VulkanComputeRaytracingRenderer::cmdRaytrace(VkCommandBuffer cmd,
    const Vector4Df &clearColor, const PushConstantRaster &light,
    const GlobalUniforms &camera, const VkExtent2D &size,
    const RaytracingSettings &settings)
{
    const PushConstantRay pushConstant = PushConstantRayBuilder::build(
        clearColor, light, camera, settings, MAX_SUPPORTED_BOUNCES);

    // The whole set is pushed: 10 descriptors, under the 32 that Vulkan 1.4
    // guarantees (maxPushDescriptors)
    const VkDescriptorImageInfo imageInfo{
        VK_NULL_HANDLE, outputImageView, VK_IMAGE_LAYOUT_GENERAL};
    VkWriteDescriptorSet writes[1 + BUFFER_BINDING_COUNT];
    writes[0] = bindings.makeWrite(VK_NULL_HANDLE, eComputeOutImage, &imageInfo);
    for (uint32_t i = 0; i < BUFFER_BINDING_COUNT; i++) {
        writes[1 + i] = bindings.makeWrite(
            VK_NULL_HANDLE, BUFFER_BINDINGS[i], &bufferInfos[i]);
    }

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
    vkCmdPushDescriptorSet(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipelineLayout,
        0, 1 + BUFFER_BINDING_COUNT, writes);
    vkCmdPushConstants(cmd, pipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0,
        sizeof(PushConstantRay), &pushConstant);
    vkCmdDispatch(cmd, (size.width + WORKGROUP_SIZE - 1) / WORKGROUP_SIZE,
        (size.height + WORKGROUP_SIZE - 1) / WORKGROUP_SIZE, 1);
}

int
VulkanComputeRaytracingRenderer::getMaxSupportedBounces() const
{
    return MAX_SUPPORTED_BOUNCES;
}

void
VulkanComputeRaytracingRenderer::destroy()
{
    if (vkDevice == VK_NULL_HANDLE) {
        return;
    }
    vkDestroyPipeline(vkDevice, pipeline, nullptr);
    vkDestroyPipelineLayout(vkDevice, pipelineLayout, nullptr);
    vkDestroyDescriptorSetLayout(vkDevice, descriptorSetLayout, nullptr);
    pipeline = VK_NULL_HANDLE;
    pipelineLayout = VK_NULL_HANDLE;
    descriptorSetLayout = VK_NULL_HANDLE;
    outputImageView = VK_NULL_HANDLE;
    vkDevice = VK_NULL_HANDLE;
}
