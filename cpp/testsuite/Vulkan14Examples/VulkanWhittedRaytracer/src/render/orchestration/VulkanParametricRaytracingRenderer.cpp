#include <cstdio>
#include "java/util/ArrayList.txx"

#include "render/common/ParametricBindings.h"
#include "render/common/PushConstantRayBuilder.h"
#include "render/orchestration/VulkanParametricRaytracingRenderer.h"
#include "render/scene/VulkanParametricSceneRenderer.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/render/vulkan14/shader/VulkanSpirvReader.h"

const char *VulkanParametricRaytracingRenderer::SHADER_FILES[] = {
    "parametricRayGeneration.comp.spv", "parametricIntersect.comp.spv",
    "parametricShade.comp.spv", "parametricShadowResolve.comp.spv",
    "parametricQueueDispatch.comp.spv"};

/** std430 sizes of ParametricRay, ParametricHit and ParametricColor (path
attenuation, pending light) of parametricCommon.glsl */
static const VkDeviceSize RAY_SIZE = 24;
static const VkDeviceSize HIT_SIZE = 12;
static const VkDeviceSize PATH_SIZE = 12;
static const VkDeviceSize PENDING_LIGHT_SIZE = 12;
/** Queue counters (parametricCommon.glsl): uint queueCounts[4], then the
VkDispatchIndirectCommand of each queue, 16 bytes apart */
static const VkDeviceSize QUEUE_DISPATCH_OFFSET = 16;
static const VkDeviceSize QUEUE_DISPATCH_STRIDE = 16;

VulkanParametricRaytracingRenderer::VulkanParametricRaytracingRenderer()
    : vkDevice(VK_NULL_HANDLE), vkPhysicalDevice(VK_NULL_HANDLE),
      resourceAllocator(nullptr), maxWorkGroupCountX(65535),
      descriptorSetLayout(VK_NULL_HANDLE), pipelineLayout(VK_NULL_HANDLE),
      pipelines{}, outputImageView(VK_NULL_HANDLE), extent{0, 0},
      tileSize(0), tileExtent{0, 0}, rayBuffersCreated(false)
{
}

void
VulkanParametricRaytracingRenderer::init(VkDevice device,
    VkPhysicalDevice physicalDevice, VulkanResourceAllocator *allocator)
{
    vkDevice = device;
    vkPhysicalDevice = physicalDevice;
    resourceAllocator = allocator;
}

void
VulkanParametricRaytracingRenderer::setTileSize(uint32_t inTileSize)
{
    tileSize = inTileSize;
}

bool
VulkanParametricRaytracingRenderer::checkLimits()
{
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(vkPhysicalDevice, &properties);
    const VkPhysicalDeviceLimits &limits = properties.limits;
    maxWorkGroupCountX = limits.maxComputeWorkGroupCount[0];
    if (limits.maxComputeWorkGroupInvocations < WORKGROUP_SIZE ||
        limits.maxComputeWorkGroupSize[0] < WORKGROUP_SIZE) {
        fprintf(stderr,
            "Compute workgroups of %u invocations are not supported (max %u "
            "invocations, width %u)\n",
            WORKGROUP_SIZE, limits.maxComputeWorkGroupInvocations,
            limits.maxComputeWorkGroupSize[0]);
        return false;
    }
    if (limits.maxPushConstantsSize < sizeof(PushConstantParametric)) {
        fprintf(stderr, "Push constants of %u bytes are not supported (max %u)\n",
            static_cast<uint32_t>(sizeof(PushConstantParametric)),
            limits.maxPushConstantsSize);
        return false;
    }
    return true;
}

void
VulkanParametricRaytracingRenderer::createDescriptorSetLayout()
{
    const VkShaderStageFlags stage = VK_SHADER_STAGE_COMPUTE_BIT;
    bindings.addBinding(
        eParametricOutImage, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, stage);
    const uint32_t buffers[] = {eParametricRays, eParametricHits,
        eParametricPaths, eParametricMaterials, eParametricSpheres,
        eParametricInfinitePlanes, eParametricQueues, eParametricQueueCounters,
        eParametricPendingLight};
    for (uint32_t i = 0; i < sizeof(buffers) / sizeof(buffers[0]); i++) {
        bindings.addBinding(
            buffers[i], VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, stage);
    }
    descriptorSetLayout = bindings.createPushLayout(vkDevice);
}

void
VulkanParametricRaytracingRenderer::createRayBuffers(const VkExtent2D &size)
{
    tileExtent = size;
    if (tileSize > 0) {
        tileExtent.width = size.width < tileSize ? size.width : tileSize;
        tileExtent.height = size.height < tileSize ? size.height : tileSize;
    }
    const VkDeviceSize pixels =
        static_cast<VkDeviceSize>(tileExtent.width) * tileExtent.height;
    const VkBufferUsageFlags storage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    rayBuffer = resourceAllocator->createBuffer(2 * pixels * RAY_SIZE, storage);
    hitBuffer = resourceAllocator->createBuffer(2 * pixels * HIT_SIZE, storage);
    pathBuffer = resourceAllocator->createBuffer(pixels * PATH_SIZE, storage);
    pendingLightBuffer =
        resourceAllocator->createBuffer(pixels * PENDING_LIGHT_SIZE, storage);
    queueBuffer = resourceAllocator->createBuffer(
        QUEUE_COUNT * pixels * sizeof(uint32_t), storage);
    queueCounterBuffer = resourceAllocator->createBuffer(
        QUEUE_DISPATCH_OFFSET + QUEUE_COUNT * QUEUE_DISPATCH_STRIDE,
        storage | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
    rayBuffersCreated = true;
    extent = size;
}

void
VulkanParametricRaytracingRenderer::destroyRayBuffers()
{
    if (!rayBuffersCreated) {
        return;
    }
    resourceAllocator->destroy(rayBuffer);
    resourceAllocator->destroy(hitBuffer);
    resourceAllocator->destroy(pathBuffer);
    resourceAllocator->destroy(pendingLightBuffer);
    resourceAllocator->destroy(queueBuffer);
    resourceAllocator->destroy(queueCounterBuffer);
    rayBuffersCreated = false;
}

bool
VulkanParametricRaytracingRenderer::createPipelines(
    const VulkanSpirvReader &spirvReader, VkImageView inOutputImageView,
    const VkExtent2D &size)
{
    if (!checkLimits()) {
        return false;
    }
    createDescriptorSetLayout();
    setOutputImage(inOutputImageView, size);

    VkPushConstantRange pushConstantRange;
    pushConstantRange.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    pushConstantRange.offset = 0;
    pushConstantRange.size = sizeof(PushConstantParametric);
    VkPipelineLayoutCreateInfo layoutInfo{
        VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    layoutInfo.setLayoutCount = 1;
    layoutInfo.pSetLayouts = &descriptorSetLayout;
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges = &pushConstantRange;
    if (vkCreatePipelineLayout(vkDevice, &layoutInfo, nullptr, &pipelineLayout) !=
        VK_SUCCESS) {
        fprintf(stderr, "Parametric pipeline layout creation failed\n");
        return false;
    }

    for (int i = 0; i < STAGE_COUNT; i++) {
        VkShaderModule module =
            spirvReader.createShaderModule(vkDevice, SHADER_FILES[i]);
        if (module == VK_NULL_HANDLE) {
            fprintf(stderr, "Cannot load %s\n", SHADER_FILES[i]);
            return false;
        }
        VkComputePipelineCreateInfo pipelineInfo{
            VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        pipelineInfo.stage.sType =
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        pipelineInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        pipelineInfo.stage.module = module;
        pipelineInfo.stage.pName = "main";
        pipelineInfo.layout = pipelineLayout;
        const VkResult result = vkCreateComputePipelines(
            vkDevice, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipelines[i]);
        vkDestroyShaderModule(vkDevice, module, nullptr);
        if (result != VK_SUCCESS) {
            fprintf(stderr, "Parametric pipeline creation failed: %s\n",
                SHADER_FILES[i]);
            return false;
        }
    }
    return true;
}

void
VulkanParametricRaytracingRenderer::setOutputImage(
    VkImageView inOutputImageView, const VkExtent2D &size)
{
    outputImageView = inOutputImageView;
    if (rayBuffersCreated && size.width == extent.width &&
        size.height == extent.height) {
        return;
    }
    destroyRayBuffers();
    createRayBuffers(size);
}

void
VulkanParametricRaytracingRenderer::cmdComputeBarrier(VkCommandBuffer cmd)
{
    VkMemoryBarrier2 barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    barrier.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    barrier.srcAccessMask = VK_ACCESS_2_SHADER_WRITE_BIT;
    // The queue sizes are also read as vkCmdDispatchIndirect arguments
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT |
        VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
    barrier.dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT |
        VK_ACCESS_2_SHADER_WRITE_BIT | VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
    VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.memoryBarrierCount = 1;
    dependency.pMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(cmd, &dependency);
}

void
VulkanParametricRaytracingRenderer::computeGroups(
    uint32_t invocations, uint32_t &outX, uint32_t &outY) const
{
    // Rows of workgroups when one row would pass maxComputeWorkGroupCount[0]
    // (parametricInvocationIndex)
    const uint32_t groups = (invocations + WORKGROUP_SIZE - 1) / WORKGROUP_SIZE;
    outX = groups < maxWorkGroupCountX ? groups : maxWorkGroupCountX;
    outY = outX == 0 ? 1 : (groups + outX - 1) / outX;
}

void
VulkanParametricRaytracingRenderer::cmdDispatchPixels(VkCommandBuffer cmd,
    Stage stage, PushConstantParametric &pushConstant, uint32_t pixels)
{
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipelines[stage]);
    vkCmdPushConstants(cmd, pipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0,
        sizeof(PushConstantParametric), &pushConstant);
    uint32_t groupsX;
    uint32_t groupsY;
    computeGroups(pixels, groupsX, groupsY);
    vkCmdDispatch(cmd, groupsX, groupsY, 1);
    cmdComputeBarrier(cmd);
}

void
VulkanParametricRaytracingRenderer::cmdDispatchQueue(VkCommandBuffer cmd,
    Stage stage, PushConstantParametric &pushConstant, Queue queue,
    uint32_t firstRay, bool anyHit)
{
    pushConstant.firstRay = static_cast<int32_t>(firstRay);
    pushConstant.queue = queue;
    pushConstant.anyHitOrResetMask = anyHit ? 1 : 0;
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipelines[stage]);
    vkCmdPushConstants(cmd, pipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0,
        sizeof(PushConstantParametric), &pushConstant);
    vkCmdDispatchIndirect(cmd, queueCounterBuffer.buffer,
        QUEUE_DISPATCH_OFFSET + queue * QUEUE_DISPATCH_STRIDE);
    cmdComputeBarrier(cmd);
}

void
VulkanParametricRaytracingRenderer::cmdSizeQueues(VkCommandBuffer cmd,
    PushConstantParametric &pushConstant, uint32_t sizeMask, uint32_t resetMask)
{
    pushConstant.sizeMaskOrBounce = static_cast<int32_t>(sizeMask);
    pushConstant.anyHitOrResetMask = static_cast<int32_t>(resetMask);
    vkCmdBindPipeline(
        cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipelines[QUEUE_DISPATCH]);
    vkCmdPushConstants(cmd, pipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0,
        sizeof(PushConstantParametric), &pushConstant);
    vkCmdDispatch(cmd, 1, 1, 1);
    cmdComputeBarrier(cmd);
}

void
VulkanParametricRaytracingRenderer::cmdResetQueues(
    VkCommandBuffer cmd, uint32_t pixels)
{
    // The previous frame may still read the counters (dispatch arguments)
    VkMemoryBarrier2 barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    barrier.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT |
        VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
    barrier.srcAccessMask = VK_ACCESS_2_SHADER_READ_BIT |
        VK_ACCESS_2_SHADER_WRITE_BIT | VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
    barrier.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.memoryBarrierCount = 1;
    dependency.pMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(cmd, &dependency);

    uint32_t counters[(QUEUE_DISPATCH_OFFSET + QUEUE_COUNT * QUEUE_DISPATCH_STRIDE) /
        sizeof(uint32_t)] = {};
    counters[ACTIVE_QUEUE_0] = pixels;
    uint32_t *firstDispatch = counters + QUEUE_DISPATCH_OFFSET / sizeof(uint32_t);
    computeGroups(pixels, firstDispatch[0], firstDispatch[1]);
    firstDispatch[2] = 1;
    vkCmdUpdateBuffer(cmd, queueCounterBuffer.buffer, 0, sizeof(counters), counters);

    barrier.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
    barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT |
        VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
    barrier.dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT |
        VK_ACCESS_2_SHADER_WRITE_BIT | VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
    vkCmdPipelineBarrier2(cmd, &dependency);
}

void
VulkanParametricRaytracingRenderer::cmdRaytrace(VkCommandBuffer cmd,
    const VulkanParametricSceneRenderer &scene, const Vector4Df &clearColor,
    const PushConstantRaster &light, const GlobalUniforms &camera,
    const RaytracingSettings &settings)
{
    PushConstantParametric pushConstant;
    pushConstant.ray = PushConstantRayBuilder::build(
        clearColor, light, camera, settings, MAX_SUPPORTED_BOUNCES);
    pushConstant.maxWorkGroupCountX = static_cast<int32_t>(maxWorkGroupCountX);
    pushConstant.sphereCount = static_cast<int32_t>(scene.getSphereCount());
    pushConstant.infinitePlaneCount =
        static_cast<int32_t>(scene.getInfinitePlaneCount());

    const VkDescriptorImageInfo imageInfo{
        VK_NULL_HANDLE, outputImageView, VK_IMAGE_LAYOUT_GENERAL};
    const uint32_t OWN_BUFFER_COUNT = 6;
    const uint32_t BUFFER_COUNT = OWN_BUFFER_COUNT + 3;
    VkDescriptorBufferInfo bufferInfos[BUFFER_COUNT];
    const uint32_t bufferBindings[BUFFER_COUNT] = {eParametricRays,
        eParametricHits, eParametricPaths, eParametricQueues,
        eParametricQueueCounters, eParametricPendingLight,
        eParametricMaterials, eParametricSpheres, eParametricInfinitePlanes};
    const VulkanBufferResource *ownBuffers[OWN_BUFFER_COUNT] = {&rayBuffer,
        &hitBuffer, &pathBuffer, &queueBuffer, &queueCounterBuffer,
        &pendingLightBuffer};
    for (uint32_t i = 0; i < OWN_BUFFER_COUNT; i++) {
        bufferInfos[i].buffer = ownBuffers[i]->buffer;
        bufferInfos[i].offset = 0;
        bufferInfos[i].range = VK_WHOLE_SIZE;
    }
    bufferInfos[OWN_BUFFER_COUNT] = scene.getMaterialBuffer();
    bufferInfos[OWN_BUFFER_COUNT + 1] = scene.getSphereBuffer();
    bufferInfos[OWN_BUFFER_COUNT + 2] = scene.getInfinitePlaneBuffer();
    VkWriteDescriptorSet writes[1 + BUFFER_COUNT];
    writes[0] = bindings.makeWrite(VK_NULL_HANDLE, eParametricOutImage, &imageInfo);
    for (uint32_t i = 0; i < BUFFER_COUNT; i++) {
        writes[1 + i] = bindings.makeWrite(
            VK_NULL_HANDLE, bufferBindings[i], &bufferInfos[i]);
    }
    // Pushed once: every pipeline has the same layout, so the set stays
    // bound across vkCmdBindPipeline
    vkCmdPushDescriptorSet(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipelineLayout,
        0, 1 + BUFFER_COUNT, writes);

    // The previous frame may still use the ray buffers
    cmdComputeBarrier(cmd);
    for (uint32_t y = 0; y < extent.height; y += tileExtent.height) {
        for (uint32_t x = 0; x < extent.width; x += tileExtent.width) {
            const uint32_t width = extent.width - x < tileExtent.width
                ? extent.width - x : tileExtent.width;
            const uint32_t height = extent.height - y < tileExtent.height
                ? extent.height - y : tileExtent.height;
            cmdTraceTile(cmd, pushConstant, x, y, width, height);
        }
    }
}

void
VulkanParametricRaytracingRenderer::cmdTraceTile(VkCommandBuffer cmd,
    PushConstantParametric &pushConstant, uint32_t x, uint32_t y,
    uint32_t width, uint32_t height)
{
    const uint32_t pixels = width * height;
    pushConstant.pixels = static_cast<int32_t>(pixels);
    pushConstant.tileX = static_cast<int32_t>(x);
    pushConstant.tileY = static_cast<int32_t>(y);
    pushConstant.tileWidth = static_cast<int32_t>(width);
    const int steps = pushConstant.ray.maxBounces + 1;

    cmdResetQueues(cmd, pixels);
    cmdDispatchPixels(cmd, RAY_GENERATION, pushConstant, pixels);
    // Queues alternate: the shading fills the next active queue and this
    // bounce's shadow queue while the queues used by the previous bounce
    // are emptied.
    for (int step = 0; step < steps; step++) {
        const bool even = (step % 2) == 0;
        const Queue active = even ? ACTIVE_QUEUE_0 : ACTIVE_QUEUE_1;
        const Queue next = even ? ACTIVE_QUEUE_1 : ACTIVE_QUEUE_0;
        const Queue shadow = even ? SHADOW_QUEUE_0 : SHADOW_QUEUE_1;
        const Queue previousShadow = even ? SHADOW_QUEUE_1 : SHADOW_QUEUE_0;
        pushConstant.appendQueue = next;
        pushConstant.shadowAppendQueue = shadow;
        cmdDispatchQueue(cmd, INTERSECT, pushConstant, active, 0, false);
        pushConstant.sizeMaskOrBounce = step;
        cmdDispatchQueue(cmd, SHADE, pushConstant, active, 0, false);
        cmdSizeQueues(cmd, pushConstant, (1u << shadow) | (1u << next),
            (1u << active) | (1u << previousShadow));
        cmdDispatchQueue(cmd, INTERSECT, pushConstant, shadow, pixels, true);
        cmdDispatchQueue(cmd, SHADOW_RESOLVE, pushConstant, shadow, 0, false);
    }
}

void
VulkanParametricRaytracingRenderer::destroy()
{
    if (vkDevice == VK_NULL_HANDLE) {
        return;
    }
    destroyRayBuffers();
    for (int i = 0; i < STAGE_COUNT; i++) {
        vkDestroyPipeline(vkDevice, pipelines[i], nullptr);
        pipelines[i] = VK_NULL_HANDLE;
    }
    vkDestroyPipelineLayout(vkDevice, pipelineLayout, nullptr);
    vkDestroyDescriptorSetLayout(vkDevice, descriptorSetLayout, nullptr);
    pipelineLayout = VK_NULL_HANDLE;
    descriptorSetLayout = VK_NULL_HANDLE;
    outputImageView = VK_NULL_HANDLE;
    vkDevice = VK_NULL_HANDLE;
}
