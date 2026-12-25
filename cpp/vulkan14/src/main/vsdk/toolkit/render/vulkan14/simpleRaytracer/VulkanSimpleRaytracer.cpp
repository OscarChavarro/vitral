#include <cstdio>
#include <cstring>

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/ZBuffer.h"
#include "vsdk/toolkit/processing/StopWatch.h"
#include "vsdk/toolkit/render/raytracing/DepthBufferEncoder.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"
#include "vsdk/toolkit/render/vulkan14/simpleRaytracer/VulkanSimpleRaytracer.h"

/** Values of `frame[]` in `shadingTables.glsl` */
static const int FRAME_SIZE = 18;

VulkanSimpleRaytracer::VulkanSimpleRaytracer(VulkanSession &inSession)
    : session(inSession), doublePrecision(false), hardwareRayTracing(false), shadingBuffers{},
      outputPixels(0), accelerationStructure(inSession), pipelineCreated(false),
      pipelineWithHardware(false), pipelineWithDoubles(false), pipelineWithCsg(false),
      pipelineGeometryTypes(0), ready(false), preparationTime(0.0), uploadTime(0.0), traceTime(0.0)
{
    sceneBuffers.init(session.getAllocator());
}

VulkanSimpleRaytracer::~VulkanSimpleRaytracer()
{
    pipeline.destroy();
    rayTracingPipeline.destroy();
    accelerationStructure.destroy();
    sceneBuffers.destroy();
    for (uint32_t i = 0; i < SHADING_BUFFER_COUNT; i++) {
        destroyBuffer(shadingBuffers[i]);
    }
    destroyBuffer(frameBuffer);
    destroyBuffer(outputBuffer);
    destroyBuffer(distanceBuffer);
}

void
VulkanSimpleRaytracer::destroyBuffer(VulkanBufferResource &buffer)
{
    if (buffer.buffer != VK_NULL_HANDLE) {
        session.getAllocator()->destroy(buffer);
        buffer = VulkanBufferResource();
    }
}

void
VulkanSimpleRaytracer::setDoublePrecision(bool value)
{
    doublePrecision = value;
    ready = false;
}

void
VulkanSimpleRaytracer::setHardwareRayTracing(bool value)
{
    hardwareRayTracing = value;
    ready = false;
}

bool
VulkanSimpleRaytracer::isHardwareUsed() const
{
    return hardwareRayTracing && !doublePrecision && session.isRayTracingEnabled();
}

void
VulkanSimpleRaytracer::uploadShading(VkCommandBuffer cmd)
{
    VulkanResourceAllocator *allocator = session.getAllocator();
    for (uint32_t i = 0; i < SHADING_BUFFER_COUNT; i++) {
        destroyBuffer(shadingBuffers[i]);
    }
    const VkBufferUsageFlags usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    if (doublePrecision) {
        shadingBuffers[0] = allocator->createBuffer(cmd, shadingTables.getNumbers(), usage);
    }
    else {
        const java::ArrayList<double> &numbers = shadingTables.getNumbers();
        java::ArrayList<float> singles(numbers.size());
        for (long int i = 0; i < numbers.size(); i++) {
            singles.add(static_cast<float>(numbers.get(i)));
        }
        shadingBuffers[0] = allocator->createBuffer(cmd, singles, usage);
    }
    shadingBuffers[1] = allocator->createBuffer(cmd, shadingTables.getIntegers(), usage);
    // A buffer cannot be empty
    java::ArrayList<uint32_t> none;
    none.add(0);
    shadingBuffers[2] = allocator->createBuffer(
        cmd, shadingTables.getTexels().size() > 0 ? shadingTables.getTexels() : none, usage);
}

template <class T>
void
VulkanSimpleRaytracer::configurePipeline(T &target, VkShaderStageFlags stages)
{
    const uint32_t bindingCount = VulkanSceneBuffers::BINDING_COUNT + SHADING_BUFFER_COUNT + 3;
    target.reset();
    for (uint32_t i = 0; i < bindingCount; i++) {
        target.getBindings().addBinding(i, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, stages);
    }
    target.addSpecializationConstant(0, preparedScene.getTables().getGeometryTypes());
    target.addSpecializationConstant(1, preparedScene.getMaximumCsgLeaves() > 0 ? 1 : 0);
}

/** The compiler of the device takes seconds: a pipeline is kept while the
scenes need the same one */
bool
VulkanSimpleRaytracer::ensurePipeline()
{
    const uint32_t geometryTypes = preparedScene.getTables().getGeometryTypes();
    const bool withCsg = preparedScene.getMaximumCsgLeaves() > 0;
    if (pipelineCreated && pipelineWithHardware == isHardwareUsed() &&
        pipelineWithDoubles == doublePrecision && pipelineWithCsg == withCsg &&
        pipelineGeometryTypes == geometryTypes) {
        return true;
    }
    pipelineWithHardware = isHardwareUsed();
    pipelineWithDoubles = doublePrecision;
    pipelineWithCsg = withCsg;
    pipelineGeometryTypes = geometryTypes;
    pipelineCreated = createPipeline();
    return pipelineCreated;
}

bool
VulkanSimpleRaytracer::createPipeline()
{
    if (isHardwareUsed()) {
        const VulkanSpirvReader &reader = session.getSpirvReader();
        VulkanRayTracingPipeline &rays = rayTracingPipeline;
        configurePipeline(rays, VulkanRayTracingPipeline::STAGES);
        rays.getBindings().addBinding(
            VulkanSceneBuffers::BINDING_COUNT + SHADING_BUFFER_COUNT + 3,
            VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1, VulkanRayTracingPipeline::STAGES);
        rays.setRayGeneration(session.getDevice(), reader, "simpleRaytracer.rgen.spv");
        rays.addMiss(reader, "simpleRaytracer.rmiss.spv");
        rays.addMiss(reader, "simpleRaytracer.rmiss.shadow.spv");
        rays.addHitGroup(reader, "", "simpleRaytracer.rchit.spv", "simpleRaytracer.rahit.spv");
        rays.addHitGroup(reader, "simpleRaytracer.rint.spv", "simpleRaytracer.rchit.solid.spv",
            "simpleRaytracer.rahit.solid.spv");
        return rays.create(
            session.getPhysicalDevice(), session.getAllocator(), PUSH_CONSTANT_SIZE);
    }
    configurePipeline(pipeline, VK_SHADER_STAGE_COMPUTE_BIT);
    return pipeline.create(session.getDevice(), session.getPipelineCache(),
        session.getSpirvReader(),
        doublePrecision ? "simpleRaytracer.comp.double.spv" : "simpleRaytracer.comp.spv",
        PUSH_CONSTANT_SIZE);
}

bool
VulkanSimpleRaytracer::setScene(
    SimpleSceneSnapshot &snapshot, const RendererConfiguration &configuration)
{
    StopWatch watch;
    watch.start();
    ready = false;
    snapshot.prepare();
    const PreparedSimpleScene &scene = *snapshot.getPreparedScene();
    preparedScene.setPolygonalApproximation(configuration.isUsePolygonalApproximationOnGpuSet());
    preparedScene.build(scene);
    for (long int i = 0; i < preparedScene.getApproximatedBodies().size(); i++) {
        printf("Vulkan: traced as polygons, without a shader of its own: %s\n",
            preparedScene.getApproximatedBodies().get(i).c_str());
    }
    const bool isShadingKnown = shadingTables.build(
        scene, snapshot.getLights(), snapshot.getBackground(), configuration);
    preparationTime = watch.getElapsedRealTime();
    if (!isShadingKnown || preparedScene.getUnsupportedBodies().size() > 0) {
        return false;
    }

    watch.start();
    VkCommandBuffer cmd = session.getCommandPool().createCommandBuffer();
    sceneBuffers.upload(cmd, preparedScene.getTables(), doublePrecision);
    uploadShading(cmd);
    session.submitAndWait(cmd);
    ready = (!isHardwareUsed() || accelerationStructure.build(scene, preparedScene.getTables())) &&
        ensurePipeline();
    uploadTime = watch.getElapsedRealTime();
    return ready;
}

java::ArrayList<java::String>
VulkanSimpleRaytracer::getUnsupportedFeatures() const
{
    return preparedScene.getUnsupportedBodies();
}

/** The rays of `CameraRaySampler::generateRayFromViewPlane` */
void
VulkanSimpleRaytracer::writeCamera(const CameraSnapshot &camera)
{
    Vector3Dd values[6];
    values[0] = camera.getEyePosition();
    if (camera.getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL) {
        const double zoom = camera.getOrthogonalZoom();
        const double aspect = camera.getViewportXSize() / camera.getViewportYSize();
        values[1] = camera.getFront();
        values[2] = camera.getLeft().multiply(-2.0 * aspect / zoom);
        values[4] = camera.getUp().multiply(2.0 / zoom);
    }
    else {
        values[1] = camera.getDir();
        values[3] = camera.getRightWithScale();
        values[5] = camera.getUpWithScale();
    }
    double numbers[FRAME_SIZE];
    float singles[FRAME_SIZE];
    for (int i = 0; i < 6; i++) {
        numbers[3 * i] = values[i].x();
        numbers[3 * i + 1] = values[i].y();
        numbers[3 * i + 2] = values[i].z();
    }
    for (int i = 0; i < FRAME_SIZE; i++) {
        singles[i] = static_cast<float>(numbers[i]);
    }
    VulkanResourceAllocator *allocator = session.getAllocator();
    if (frameBuffer.buffer == VK_NULL_HANDLE) {
        frameBuffer = allocator->createBuffer(sizeof(numbers), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    }
    void *target = allocator->map(frameBuffer);
    if (doublePrecision) {
        memcpy(target, numbers, sizeof(numbers));
    }
    else {
        memcpy(target, singles, sizeof(singles));
    }
    allocator->unmap(frameBuffer);
}

void
VulkanSimpleRaytracer::createOutput(int width, int height)
{
    const long int pixels = static_cast<long int>(width) * height;
    if (outputBuffer.buffer != VK_NULL_HANDLE && outputPixels == pixels) {
        return;
    }
    destroyBuffer(outputBuffer);
    destroyBuffer(distanceBuffer);
    const VkMemoryPropertyFlags properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
        VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
    outputBuffer = session.getAllocator()->createBuffer(
        sizeof(uint32_t) * pixels, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, properties);
    distanceBuffer = session.getAllocator()->createBuffer(
        sizeof(float) * pixels, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, properties);
    outputPixels = pixels;
}

void
VulkanSimpleRaytracer::traceRows(const java::ArrayList<VkDescriptorBufferInfo> &buffers,
    int width, int height, int firstRow, int rows)
{
    const int32_t constants[6] = {0, firstRow, width, rows, width, height};
    VkCommandBuffer cmd = session.getCommandPool().createCommandBuffer();
    if (isHardwareUsed()) {
        rayTracingPipeline.cmdBind(cmd, buffers, accelerationStructure.getHandle());
        rayTracingPipeline.cmdPushConstants(cmd, constants);
        rayTracingPipeline.cmdTraceRays(
            cmd, static_cast<uint32_t>(width), static_cast<uint32_t>(rows));
    }
    else {
        pipeline.cmdBind(cmd, buffers);
        pipeline.cmdPushConstants(cmd, constants);
        vkCmdDispatch(cmd, static_cast<uint32_t>(width + ROWS_PER_GROUP - 1) / ROWS_PER_GROUP,
            static_cast<uint32_t>(rows + ROWS_PER_GROUP - 1) / ROWS_PER_GROUP, 1);
    }
    VkMemoryBarrier2 barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    barrier.srcStageMask = isHardwareUsed() ? VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR :
                                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    barrier.srcAccessMask = VK_ACCESS_2_SHADER_WRITE_BIT;
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
    barrier.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
    VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.memoryBarrierCount = 1;
    dependency.pMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(cmd, &dependency);
    session.submitAndWait(cmd);
}

bool
VulkanSimpleRaytracer::readImage(RGBImageUncompressed &outImage)
{
    VulkanResourceAllocator *allocator = session.getAllocator();
    const uint32_t *pixels = static_cast<const uint32_t *>(allocator->map(outputBuffer));
    if (pixels == nullptr) {
        return false;
    }
    const long int width = outImage.getXSize();
    const long int height = outImage.getYSize();
    char *raw = outImage.getRawImageDirectBuffer();
    for (long int y = 0; y < height; y++) {
        // The rows of the image are stored the last one first
        char *target = raw + 3 * width * (height - 1 - y);
        for (long int x = 0; x < width; x++) {
            const uint32_t value = pixels[y * width + x];
            target[3 * x] = static_cast<char>(value & 255u);
            target[3 * x + 1] = static_cast<char>((value >> 8) & 255u);
            target[3 * x + 2] = static_cast<char>((value >> 16) & 255u);
        }
    }
    allocator->unmap(outputBuffer);
    return true;
}

bool
VulkanSimpleRaytracer::readDepth(
    const CameraSnapshot &camera, DepthBufferMode depthMode, ZBuffer &outDepth)
{
    VulkanResourceAllocator *allocator = session.getAllocator();
    const float *distances = static_cast<const float *>(allocator->map(distanceBuffer));
    if (distances == nullptr) {
        return false;
    }
    const DepthBufferEncoder encoder(depthMode, &camera);
    const CameraRaySampler sampler(camera);
    const long int width = outDepth.getXSize();
    for (int y = 0; y < outDepth.getYSize(); y++) {
        for (int x = 0; x < outDepth.getXSize(); x++) {
            const float distance = distances[y * width + x];
            const Ray ray = sampler.generateRay(x + 0.5, y + 0.5);
            outDepth.setDepth(x, y, encoder.encode(ray.getOrigin(), ray.getDirection(),
                distance >= 0.0f ? distance : java::Double::POSITIVE_INFINITY));
        }
    }
    allocator->unmap(distanceBuffer);
    return true;
}

bool
VulkanSimpleRaytracer::execute(const CameraSnapshot &camera, RGBImageUncompressed &outImage)
{
    return execute(camera, outImage, DepthBufferMode::NONE, nullptr);
}

bool
VulkanSimpleRaytracer::execute(const CameraSnapshot &camera, RGBImageUncompressed &outImage,
    DepthBufferMode depthMode, ZBuffer *outDepth)
{
    if (!ready) {
        return false;
    }
    StopWatch watch;
    watch.start();
    const int width = outImage.getXSize();
    const int height = outImage.getYSize();
    writeCamera(camera);
    createOutput(width, height);

    java::ArrayList<VkDescriptorBufferInfo> buffers;
    for (uint32_t i = 0; i < VulkanSceneBuffers::BINDING_COUNT; i++) {
        buffers.add(sceneBuffers.getDescriptor(i));
    }
    buffers.add({frameBuffer.buffer, 0, VK_WHOLE_SIZE});
    for (uint32_t i = 0; i < SHADING_BUFFER_COUNT; i++) {
        buffers.add({shadingBuffers[i].buffer, 0, VK_WHOLE_SIZE});
    }
    buffers.add({outputBuffer.buffer, 0, VK_WHOLE_SIZE});
    buffers.add({distanceBuffer.buffer, 0, VK_WHOLE_SIZE});

    int rows = ROWS_PER_GROUP;
    for (int row = 0; row < height;) {
        const int count = rows < height - row ? rows : height - row;
        StopWatch submission;
        submission.start();
        traceRows(buffers, width, height, row, count);
        const double time = submission.getElapsedRealTime();
        row += count;
        if (time < 0.5 * SUBMISSION_TIME) {
            rows *= 2;
        }
        else if (time > 2.0 * SUBMISSION_TIME && rows > ROWS_PER_GROUP) {
            rows /= 2;
        }
    }

    if (!readImage(outImage) ||
        (outDepth != nullptr && depthMode != DepthBufferMode::NONE &&
            !readDepth(camera, depthMode, *outDepth))) {
        return false;
    }
    traceTime = watch.getElapsedRealTime();
    return true;
}

double
VulkanSimpleRaytracer::getPreparationTime() const
{
    return preparationTime;
}

double
VulkanSimpleRaytracer::getUploadTime() const
{
    return uploadTime;
}

double
VulkanSimpleRaytracer::getTraceTime() const
{
    return traceTime;
}

VkDeviceSize
VulkanSimpleRaytracer::getSceneSizeInBytes() const
{
    return sceneBuffers.getSizeInBytes();
}
