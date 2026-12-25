#include <cstdio>
#include <math.h>
#include "java/util/ArrayList.txx"

#include "render/orchestration/VulkanRenderer.h"
#include "render/scene/GlobalUniformsBuilder.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/render/vulkan14/command/VulkanCommandPool.h"
#include "vsdk/toolkit/render/vulkan14/dynamicRendering/VulkanRenderingAttachments.h"
#include "vsdk/toolkit/render/vulkan14/image/VulkanImageReader.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

/** Compiled shaders, relative to the program working directory */
static const char *SPIRV_DIRECTORY = "../../../vulkan14/build/etc/spir-v";

VulkanRenderer::VulkanRenderer()
    : method(RaytracingMethod::RTX), vkDevice(VK_NULL_HANDLE), vkPhysicalDevice(VK_NULL_HANDLE),
      vkQueue(VK_NULL_HANDLE), queueFamilyIndex(0), surfaceAttached(false),
      traversalCountersEnabled(false),
      camera(nullptr), clearColor(1.0f, 1.0f, 1.0f, 1.0f),
      centerInstanceIndex(0), orbitingInstanceIndex(1)
{
}

void
VulkanRenderer::init(RaytracingMethod::Value inMethod, VkDevice device,
    VkPhysicalDevice physicalDevice, VkQueue queue, uint32_t inQueueFamilyIndex,
    const java::ArrayList<java::String> &searchPaths)
{
    method = inMethod == RaytracingMethod::GPU_COMPUTE ? RaytracingMethod::GPU_COMPUTE
                                                      : RaytracingMethod::RTX;
    vkDevice = device;
    vkPhysicalDevice = physicalDevice;
    vkQueue = queue;
    queueFamilyIndex = inQueueFamilyIndex;

    spirvReader.clearSearchPaths();
    for (long int i = 0; i < searchPaths.size(); i++) {
        spirvReader.addSearchPath(searchPaths.get(i) + "/" + SPIRV_DIRECTORY);
    }
    resourceAllocator.init(device, physicalDevice);
    if (method == RaytracingMethod::RTX) {
        sceneRenderer.init(device, queueFamilyIndex, &resourceAllocator);
        raytracingRenderer.init(
            device, physicalDevice, queueFamilyIndex, &resourceAllocator);
    }
    else {
        computeSceneRenderer.init(device, queueFamilyIndex, &resourceAllocator);
        computeRaytracingRenderer.init(device, physicalDevice);
    }
    // Compute only: available whatever the backend
    parametricSceneRenderer.init(device, queueFamilyIndex, &resourceAllocator);
    parametricRaytracingRenderer.init(device, physicalDevice, &resourceAllocator);
    offscreen.init(device, physicalDevice, queueFamilyIndex,
        &resourceAllocator, VK_FORMAT_R32G32B32A32_SFLOAT, false);
}

void
VulkanRenderer::setCamera(Camera *inCamera)
{
    camera = inCamera;
}

void
VulkanRenderer::setTraversalCountersEnabled(bool enabled)
{
    traversalCountersEnabled = enabled;
}

void
VulkanRenderer::printTraversalCounters()
{
    if (!traversalCountersEnabled) {
        return;
    }
    if (method != RaytracingMethod::GPU_COMPUTE) {
        printf("GPU traversal counters: not available with --method=rtx "
               "(hardware traversal)\n");
        return;
    }
    if (isParametric()) {
        printf("GPU traversal counters: not available in the parametric mode "
               "(no BVH)\n");
        return;
    }
    vkDeviceWaitIdle(vkDevice);
    VulkanComputeTraversalCounters counters;
    computeSceneRenderer.readCounters(counters);
    counters.print();
}

void
VulkanRenderer::loadModel(const java::String &fileName,
    const Matrix4x4f &transform, uint32_t sbtRecordOffset)
{
    ObjSceneData loaded;
    sceneLoader.loadModel(scene, loaded, fileName, transform, sbtRecordOffset);
    if (method == RaytracingMethod::RTX) {
        sceneRenderer.uploadModel(scene, loaded);
    }
    else {
        computeSceneRenderer.addModel(loaded);
    }
}

void
VulkanRenderer::addParametricGeometry(uint32_t instanceIndex, Geometry *geometry)
{
    if (instanceIndex >= scene.instances.size()) {
        fprintf(stderr, "Parametric geometry ignored: no instance %u\n",
            instanceIndex);
        delete geometry;
        return;
    }
    if (!VulkanParametricSceneRenderer::isSupported(geometry)) {
        fprintf(stderr, "Parametric geometry ignored: instance %u, only "
            "Sphere and InfinitePlane are supported\n", instanceIndex);
        delete geometry;
        return;
    }
    ParametricGeometry parametric;
    parametric.instanceIndex = instanceIndex;
    parametric.geometry = geometry;
    scene.parametricGeometries.add(parametric);
}

void
VulkanRenderer::setParametricTileSize(uint32_t tileSize)
{
    parametricRaytracingRenderer.setTileSize(tileSize);
}

bool
VulkanRenderer::prepare(const VkExtent2D &size)
{
    offscreen.create(size);
    updateCameraViewport();
    if (!parametricSceneRenderer.createBuffers(scene) ||
        !parametricRaytracingRenderer.createPipelines(spirvReader,
            offscreen.getColor().descriptor.imageView, offscreen.getExtent())) {
        return false;
    }
    if (method == RaytracingMethod::GPU_COMPUTE) {
        if (!computeSceneRenderer.createBuffers(scene)) {
            return false;
        }
        computeSceneRenderer.printStatistics();
        if (!computeRaytracingRenderer.createPipeline(spirvReader,
                computeSceneRenderer, offscreen.getColor().descriptor.imageView,
                traversalCountersEnabled)) {
            return false;
        }
        settings.setBouncesLimit(computeRaytracingRenderer.getMaxSupportedBounces());
        return true;
    }
    sceneRenderer.createDescriptorSet();

    java::ArrayList<VulkanBlasInput> blasInputs;
    sceneRenderer.toBlasInputs(scene, blasInputs);
    raytracingRenderer.createAccelerationStructures(scene, blasInputs);
    if (!raytracingRenderer.createPipeline(spirvReader,
            sceneRenderer.getDescriptorSetLayout(),
            offscreen.getColor().descriptor.imageView)) {
        return false;
    }
    settings.setBouncesLimit(raytracingRenderer.getMaxSupportedBounces());
    return true;
}

bool
VulkanRenderer::attachSurface(
    VkSurfaceKHR surface, uint32_t width, uint32_t height)
{
    if (!frames.init(vkDevice, vkPhysicalDevice, vkQueue, queueFamilyIndex,
            surface, width, height)) {
        return false;
    }
    VkShaderModule vertexShader =
        spirvReader.createShaderModule(vkDevice, "passthrough.vert.spv");
    VkShaderModule fragmentShader =
        spirvReader.createShaderModule(vkDevice, "post.frag.spv");
    const bool created = presentationPass.create(vkDevice, vertexShader,
        fragmentShader, frames.getColorFormat(), frames.getDepthFormat(),
        sizeof(float));
    vkDestroyShaderModule(vkDevice, vertexShader, nullptr);
    vkDestroyShaderModule(vkDevice, fragmentShader, nullptr);
    if (!created) {
        return false;
    }
    surfaceAttached = true;

    const VkExtent2D extent = frames.getExtent();
    if (extent.width != offscreen.getExtent().width ||
        extent.height != offscreen.getExtent().height) {
        offscreen.create(extent);
        setOutputImage(offscreen.getColor().descriptor.imageView);
        updateCameraViewport();
    }
    presentationPass.setInput(offscreen.getColor().descriptor);
    return true;
}

void
VulkanRenderer::resize(uint32_t width, uint32_t height)
{
    if (!surfaceAttached || width == 0 || height == 0) {
        return;
    }
    const VkExtent2D current = frames.getExtent();
    if (current.width == width && current.height == height) {
        return;
    }
    const VkExtent2D extent = frames.resize(width, height);
    offscreen.create(extent);
    setOutputImage(offscreen.getColor().descriptor.imageView);
    presentationPass.setInput(offscreen.getColor().descriptor);
    updateCameraViewport();
}

void
VulkanRenderer::updateCameraViewport()
{
    if (camera != nullptr) {
        const VkExtent2D extent = offscreen.getExtent();
        camera->updateViewportResize(
            static_cast<int>(extent.width), static_cast<int>(extent.height));
    }
}

void
VulkanRenderer::setOutputImage(VkImageView outputImageView)
{
    if (method == RaytracingMethod::RTX) {
        raytracingRenderer.setOutputImage(outputImageView);
    }
    else {
        computeRaytracingRenderer.setOutputImage(outputImageView);
    }
    parametricRaytracingRenderer.setOutputImage(
        outputImageView, offscreen.getExtent());
}

VkPipelineStageFlags2
VulkanRenderer::getTraceStage() const
{
    return method == RaytracingMethod::RTX && !isParametric()
        ? VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR
        : VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
}

void
VulkanRenderer::cmdTrace(VkCommandBuffer cmd)
{
    const VkExtent2D extent = offscreen.getExtent();
    // The camera goes in the push constants: no uniform buffer to update
    GlobalUniforms cameraMatrices;
    if (camera != nullptr) {
        cameraMatrices = GlobalUniformsBuilder::fromCamera(*camera,
            static_cast<float>(extent.width) / static_cast<float>(extent.height));
    }
    if (isParametric()) {
        cmdTraceParametric(cmd, cameraMatrices);
        return;
    }
    if (method == RaytracingMethod::GPU_COMPUTE) {
        computeSceneRenderer.cmdUpdateInstances(cmd, scene);
        const VkImageMemoryBarrier2 barrier =
            VulkanRenderingAttachments::makeImageBarrier2(
                offscreen.getColor().image, VK_IMAGE_LAYOUT_GENERAL,
                VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                VK_ACCESS_2_SHADER_WRITE_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        VulkanRenderingAttachments::cmdPipelineBarrier2(cmd, barrier);
        if (traversalCountersEnabled) {
            computeSceneRenderer.cmdResetCounters(cmd);
        }
        computeRaytracingRenderer.cmdRaytrace(
            cmd, clearColor, light, cameraMatrices, extent, settings);
        if (traversalCountersEnabled) {
            computeSceneRenderer.cmdMakeCountersAvailable(cmd);
        }
        return;
    }
    // The previous frame may still sample the image being traced again.
    const VkImageMemoryBarrier2 barrier =
        VulkanRenderingAttachments::makeImageBarrier2(offscreen.getColor().image,
            VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL,
            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
            VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
            VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR,
            VK_ACCESS_2_SHADER_WRITE_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
    VulkanRenderingAttachments::cmdPipelineBarrier2(cmd, barrier);
    raytracingRenderer.cmdRaytrace(cmd, clearColor, light, cameraMatrices,
        sceneRenderer.getDescriptorSet(), extent, settings);
}

void
VulkanRenderer::cmdTraceParametric(
    VkCommandBuffer cmd, const GlobalUniforms &cameraMatrices)
{
    parametricSceneRenderer.cmdUpdatePrimitives(cmd, scene);
    const VkImageMemoryBarrier2 barrier =
        VulkanRenderingAttachments::makeImageBarrier2(offscreen.getColor().image,
            VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL,
            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
            VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
            VK_ACCESS_2_SHADER_WRITE_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
    VulkanRenderingAttachments::cmdPipelineBarrier2(cmd, barrier);
    parametricRaytracingRenderer.cmdRaytrace(cmd, parametricSceneRenderer,
        clearColor, light, cameraMatrices, settings);
}

bool
VulkanRenderer::isParametric() const
{
    return settings.parametricGeometry;
}

void
VulkanRenderer::drawFrame()
{
    if (!surfaceAttached) {
        return;
    }
    VkCommandBuffer cmd = frames.beginFrame();
    cmdTrace(cmd);
    VulkanRenderingAttachments::cmdTransitionStorageImageForSampling(
        cmd, offscreen.getColor().image, getTraceStage());

    VkClearColorValue clear;
    clear.float32[0] = clearColor.x();
    clear.float32[1] = clearColor.y();
    clear.float32[2] = clearColor.z();
    clear.float32[3] = clearColor.w();
    frames.cmdBeginRendering(cmd, clear);
    const VkExtent2D extent = frames.getExtent();
    const float aspectRatio =
        static_cast<float>(extent.width) / static_cast<float>(extent.height);
    presentationPass.cmdDraw(cmd, extent, &aspectRatio);
    frames.cmdEndRendering(cmd);
    frames.endFrame();
}

RGBImageUncompressed *
VulkanRenderer::renderToImage()
{
    VulkanCommandPool commandPool(vkDevice, queueFamilyIndex);
    VkCommandBuffer cmd = commandPool.createCommandBuffer();
    cmdTrace(cmd);
    commandPool.submitAndWait(cmd);
    return readOffscreenImage();
}

RGBImageUncompressed *
VulkanRenderer::readOffscreenImage()
{
    vkDeviceWaitIdle(vkDevice);
    return VulkanImageReader::readColor(vkDevice, vkPhysicalDevice, vkQueue,
        queueFamilyIndex, offscreen.getColor().image, offscreen.getColorFormat(),
        offscreen.getExtent());
}

bool
VulkanRenderer::benchmarkTrace(int frameCount)
{
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(vkPhysicalDevice, &properties);
    uint32_t familyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(
        vkPhysicalDevice, &familyCount, nullptr);
    java::ArrayList<VkQueueFamilyProperties> families(familyCount);
    for (uint32_t i = 0; i < familyCount; i++) {
        families.add(VkQueueFamilyProperties());
    }
    vkGetPhysicalDeviceQueueFamilyProperties(
        vkPhysicalDevice, &familyCount, ArrayListStorage::data(families));
    const uint32_t validBits = families.get(queueFamilyIndex).timestampValidBits;
    if (validBits == 0) {
        fprintf(stderr, "GPU timing: the queue has no timestamps\n");
        return false;
    }

    VkQueryPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    poolInfo.queryType = VK_QUERY_TYPE_TIMESTAMP;
    poolInfo.queryCount = 2;
    VkQueryPool queryPool = VK_NULL_HANDLE;
    if (vkCreateQueryPool(vkDevice, &poolInfo, nullptr, &queryPool) !=
        VK_SUCCESS) {
        fprintf(stderr, "GPU timing: query pool creation failed\n");
        return false;
    }
    const uint64_t mask =
        validBits >= 64 ? ~0ull : ((1ull << validBits) - 1ull);

    double minimum = 0.0;
    double maximum = 0.0;
    double total = 0.0;
    VulkanCommandPool commandPool(vkDevice, queueFamilyIndex);
    // Frame 0 warms up (pipeline and cache first use) and is not counted
    for (int frame = 0; frame <= frameCount; frame++) {
        VkCommandBuffer cmd = commandPool.createCommandBuffer();
        vkCmdResetQueryPool(cmd, queryPool, 0, 2);
        vkCmdWriteTimestamp2(
            cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, queryPool, 0);
        cmdTrace(cmd);
        vkCmdWriteTimestamp2(
            cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, queryPool, 1);
        commandPool.submitAndWait(cmd);
        uint64_t stamps[2] = {0, 0};
        vkGetQueryPoolResults(vkDevice, queryPool, 0, 2, sizeof(stamps),
            stamps, sizeof(uint64_t),
            VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
        const double ms = static_cast<double>((stamps[1] - stamps[0]) & mask) *
            properties.limits.timestampPeriod * 1e-6;
        if (frame == 0) {
            continue;
        }
        if (frame == 1 || ms < minimum) {
            minimum = ms;
        }
        if (frame == 1 || ms > maximum) {
            maximum = ms;
        }
        total += ms;
    }
    vkDestroyQueryPool(vkDevice, queryPool, nullptr);

    const VkExtent2D extent = offscreen.getExtent();
    printf("GPU trace time (%s, %s, %ux%u, %d bounces, %d frames): "
           "min %.3f ms, avg %.3f ms, max %.3f ms\n",
        RaytracingMethod::name(method),
        isParametric() ? "parametric" : "mesh", extent.width, extent.height,
        settings.bounces, frameCount, minimum, total / frameCount, maximum);
    return true;
}

void
VulkanRenderer::configureSphereOrbit(uint32_t inCenterInstanceIndex,
    uint32_t inOrbitingInstanceIndex, float orbitRadius,
    float orbitPeriodSeconds)
{
    centerInstanceIndex = inCenterInstanceIndex;
    orbitingInstanceIndex = inOrbitingInstanceIndex;
    if (centerInstanceIndex >= scene.instances.size() ||
        orbitingInstanceIndex >= scene.instances.size()) {
        return;
    }
    const Vector3Df orbitPosition =
        scene.instances.get(orbitingInstanceIndex).transform.extractTranslation();
    const Vector3Df centerPosition =
        scene.instances.get(centerInstanceIndex).transform.extractTranslation();
    const Vector3Df rel = orbitPosition.subtract(centerPosition);
    const float initialAngle = atan2f(rel.y(), rel.x());
    animationController.setOrbitParameters(
        orbitRadius, orbitPeriodSeconds, orbitPosition.z(), initialAngle);
}

void
VulkanRenderer::updateAnimation()
{
    if (centerInstanceIndex >= scene.instances.size() ||
        orbitingInstanceIndex >= scene.instances.size()) {
        return;
    }
    Matrix4x4f &orbitingTransform =
        scene.instances.get(orbitingInstanceIndex).transform;
    const Vector3Df centerPosition =
        scene.instances.get(centerInstanceIndex).transform.extractTranslation();
    if (animationController.updateOrbitTransform(
            centerPosition, orbitingTransform)) {
        if (method == RaytracingMethod::RTX) {
            raytracingRenderer.updateTopLevelAS(scene);
        }
        else {
            // Recorded in the next frame's command buffer (cmdTrace)
            computeSceneRenderer.markInstancesDirty();
        }
    }
}

void
VulkanRenderer::destroy()
{
    if (vkDevice == VK_NULL_HANDLE) {
        return;
    }
    vkDeviceWaitIdle(vkDevice);
    if (surfaceAttached) {
        presentationPass.destroy();
        frames.deinit();
        surfaceAttached = false;
    }
    if (method == RaytracingMethod::RTX) {
        raytracingRenderer.destroy();
        sceneRenderer.destroy();
    }
    else {
        computeRaytracingRenderer.destroy();
        computeSceneRenderer.destroy();
    }
    parametricRaytracingRenderer.destroy();
    parametricSceneRenderer.destroy();
    offscreen.destroy();
    resourceAllocator.deinit();
    vkDevice = VK_NULL_HANDLE;
}

RaytracingSettings &
VulkanRenderer::getSettings()
{
    return settings;
}

AnimationController &
VulkanRenderer::getAnimationController()
{
    return animationController;
}

VkExtent2D
VulkanRenderer::getExtent() const
{
    return offscreen.getExtent();
}

RaytracingMethod::Value
VulkanRenderer::getMethod() const
{
    return method;
}
