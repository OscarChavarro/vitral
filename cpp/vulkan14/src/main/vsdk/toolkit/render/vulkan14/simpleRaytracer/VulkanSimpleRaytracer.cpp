#include <cstdio>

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
#include "vsdk/toolkit/render/vulkan14/session/VulkanComputeDevice.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanRowSubmitter.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"
#include "vsdk/toolkit/render/vulkan14/simpleRaytracer/VulkanSimpleRaytracer.h"

VulkanSimpleRaytracer::VulkanSimpleRaytracer(VulkanSession &inSession)
    : session(inSession), doublePrecision(false), hardwareRayTracing(false),
      outputWidth(0), outputHeight(0), accelerationStructure(inSession), pipelineCreated(false),
      pipelineWithHardware(false), pipelineWithDoubles(false), pipelineWithRayQueries(false), pipelineCsgBodies(0),
      pipelineGeometryTypes(0), pipelineVariant(0), ready(false), preparationTime(0.0), uploadTime(0.0), traceTime(0.0)
{
    sceneBuffers.init(session.getAllocator());
    shadingBuffers.init(session.getAllocator());
    outputBuffer.init(session.getAllocator());
    distanceBuffer.init(session.getAllocator());
}

VulkanSimpleRaytracer::~VulkanSimpleRaytracer()
{
    pipeline.destroy();
    rayTracingPipeline.destroy();
    accelerationStructure.destroy();
    sceneBuffers.destroy();
    shadingBuffers.destroy();
    destroyBuffer(frameBuffer);
    outputBuffer.destroy();
    distanceBuffer.destroy();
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

template <class T>
void
VulkanSimpleRaytracer::configurePipeline(T &target, VkShaderStageFlags stages)
{
    const uint32_t bindingCount = VulkanSceneBuffers::BINDING_COUNT + VulkanTableBuffers::BINDING_COUNT + 3;
    target.reset();
    for (uint32_t i = 0; i < bindingCount; i++) {
        target.getBindings().addBinding(i, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, stages);
    }
    target.addSpecializationConstant(0, preparedScene.getTables().getGeometryTypes());
    target.addSpecializationConstant(1, static_cast<uint32_t>(preparedScene.getCsgBodies()));
}

/** The compiler of the device takes seconds: a pipeline is kept while the
scenes need the same one */
bool
VulkanSimpleRaytracer::ensurePipeline()
{
    const uint32_t geometryTypes = preparedScene.getTables().getGeometryTypes();
    const int csgBodies = preparedScene.getCsgBodies();
    if (pipelineCreated && pipelineWithHardware == isHardwareUsed() &&
        pipelineWithDoubles == doublePrecision && pipelineWithRayQueries == isRayQueryUsed() && pipelineCsgBodies == csgBodies &&
        pipelineGeometryTypes == geometryTypes && pipelineVariant == getComputeVariant()) {
        return true;
    }
    pipelineWithHardware = isHardwareUsed();
    pipelineWithDoubles = doublePrecision;
    pipelineWithRayQueries = isRayQueryUsed();
    pipelineCsgBodies = csgBodies;
    pipelineGeometryTypes = geometryTypes;
    pipelineVariant = getComputeVariant();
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
            VulkanSceneBuffers::BINDING_COUNT + VulkanTableBuffers::BINDING_COUNT + 3,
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
    if (isRayQueryUsed()) {
        pipeline.getBindings().addBinding(VulkanSceneBuffers::BINDING_COUNT + VulkanTableBuffers::BINDING_COUNT + 3,
            VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1, VK_SHADER_STAGE_COMPUTE_BIT);
    }
    pipeline.addSpecializationConstant(2, getComputeVariant());
    return pipeline.create(session.getDevice(), session.getPipelineCache(),
        session.getSpirvReader(),
        VulkanComputeDevice::getShaderFile(getComputeStage(), doublePrecision, isRayQueryUsed()),
        PUSH_CONSTANT_SIZE);
}

void
VulkanSimpleRaytracer::prepareBodies(SimpleSceneSnapshot &)
{
}

bool
VulkanSimpleRaytracer::prepareGeometry(SimpleSceneSnapshot &snapshot,
    const RendererConfiguration &configuration, VulkanPreparedScene &outScene)
{
    outScene.setPolygonalApproximation(configuration.isUsePolygonalApproximationOnGpuSet());
    outScene.build(*snapshot.getPreparedScene());
    for (long int i = 0; i < outScene.getApproximatedBodies().size(); i++) {
        printf("Vulkan: traced as polygons, without a shader of its own: %s\n",
            outScene.getApproximatedBodies().get(i).c_str());
    }
    return outScene.getUnsupportedBodies().size() == 0;
}

java::String
VulkanSimpleRaytracer::getComputeStage() const
{
    return "simpleRaytracer.comp";
}

uint32_t
VulkanSimpleRaytracer::getComputeVariant() const
{
    return 0;
}

bool
VulkanSimpleRaytracer::isRayQueryUsed() const
{
    return false;
}

bool
VulkanSimpleRaytracer::buildRayQueryStructure(const VulkanGeometryTables &)
{
    return true;
}

VkAccelerationStructureKHR
VulkanSimpleRaytracer::getRayQueryStructure() const
{
    return VK_NULL_HANDLE;
}

bool
VulkanSimpleRaytracer::isHardwareRayTracingWanted() const
{
    return hardwareRayTracing;
}

VulkanSession &
VulkanSimpleRaytracer::getSession()
{
    return session;
}

void
VulkanSimpleRaytracer::addFrameNumbers(const CameraSnapshot &, java::ArrayList<double> &)
{
}

bool
VulkanSimpleRaytracer::setScene(
    SimpleSceneSnapshot &snapshot, const RendererConfiguration &configuration)
{
    StopWatch watch;
    watch.start();
    ready = false;
    prepareBodies(snapshot);
    snapshot.prepare();
    const PreparedSimpleScene &scene = *snapshot.getPreparedScene();
    const bool isGeometryKnown = prepareGeometry(snapshot, configuration, preparedScene);
    const bool isShadingKnown = shadingTables.build(
        scene, snapshot.getLights(), snapshot.getBackground(), configuration);
    preparationTime = watch.getElapsedRealTime();
    if (!isShadingKnown || !isGeometryKnown) {
        return false;
    }

    watch.start();
    VkCommandBuffer cmd = session.getCommandPool().createCommandBuffer();
    sceneBuffers.upload(cmd, preparedScene.getTables(), doublePrecision);
    shadingBuffers.upload(cmd, shadingTables.getNumbers(), shadingTables.getIntegers(),
        shadingTables.getTexels(), doublePrecision);
    session.submitAndWait(cmd);
    ready = (!isHardwareUsed() || accelerationStructure.build(scene, preparedScene.getTables())) &&
        (!isRayQueryUsed() || buildRayQueryStructure(preparedScene.getTables())) && ensurePipeline();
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
    java::ArrayList<double> numbers;
    for (int i = 0; i < 6; i++) {
        numbers.add(values[i].x());
        numbers.add(values[i].y());
        numbers.add(values[i].z());
    }
    addFrameNumbers(camera, numbers);
    VulkanResourceAllocator *allocator = session.getAllocator();
    if (frameBuffer.buffer == VK_NULL_HANDLE) {
        frameBuffer = allocator->createBuffer(sizeof(double) * numbers.size(),
            VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    }
    void *target = allocator->map(frameBuffer);
    for (long int i = 0; i < numbers.size(); i++) {
        if (doublePrecision) {
            static_cast<double *>(target)[i] = numbers.get(i);
        }
        else {
            static_cast<float *>(target)[i] = static_cast<float>(numbers.get(i));
        }
    }
    allocator->unmap(frameBuffer);
}

void
VulkanSimpleRaytracer::bindBuffers()
{
    boundBuffers.clear();
    for (uint32_t i = 0; i < VulkanSceneBuffers::BINDING_COUNT; i++) {
        boundBuffers.add(sceneBuffers.getDescriptor(i));
    }
    boundBuffers.add({frameBuffer.buffer, 0, VK_WHOLE_SIZE});
    for (uint32_t i = 0; i < VulkanTableBuffers::BINDING_COUNT; i++) {
        boundBuffers.add(shadingBuffers.getDescriptor(i));
    }
    boundBuffers.add(outputBuffer.getDescriptor());
    boundBuffers.add(distanceBuffer.getDescriptor());
}

void
VulkanSimpleRaytracer::cmdComputeRows(VkCommandBuffer cmd, int firstRow, int rowCount)
{
    const int32_t constants[6] = {0, firstRow, outputWidth, rowCount, outputWidth, outputHeight};
    if (isHardwareUsed()) {
        rayTracingPipeline.cmdBind(cmd, boundBuffers, accelerationStructure.getHandle());
        rayTracingPipeline.cmdPushConstants(cmd, constants);
        rayTracingPipeline.cmdTraceRays(
            cmd, static_cast<uint32_t>(outputWidth), static_cast<uint32_t>(rowCount));
        return;
    }
    if (isRayQueryUsed()) {
        pipeline.cmdBind(cmd, boundBuffers, getRayQueryStructure());
    }
    else {
        pipeline.cmdBind(cmd, boundBuffers);
    }
    pipeline.cmdPushConstants(cmd, constants);
    vkCmdDispatch(cmd, VulkanRowSubmitter::getGroupCount(outputWidth),
        VulkanRowSubmitter::getGroupCount(rowCount), 1);
}

VkPipelineStageFlags2
VulkanSimpleRaytracer::getShaderStage() const
{
    return isHardwareUsed() ? VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR :
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
}

bool
VulkanSimpleRaytracer::readImage(RGBImageUncompressed &outImage)
{
    const uint32_t *pixels = static_cast<const uint32_t *>(outputBuffer.map());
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
    outputBuffer.unmap();
    return true;
}

bool
VulkanSimpleRaytracer::readDepth(
    const CameraSnapshot &camera, DepthBufferMode depthMode, ZBuffer &outDepth)
{
    const float *distances = static_cast<const float *>(distanceBuffer.map());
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
    distanceBuffer.unmap();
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
    outputWidth = outImage.getXSize();
    outputHeight = outImage.getYSize();
    const VkDeviceSize pixels = static_cast<VkDeviceSize>(outputWidth) * outputHeight;
    writeCamera(camera);
    outputBuffer.resize(sizeof(uint32_t) * pixels);
    distanceBuffer.resize(sizeof(float) * pixels);
    bindBuffers();
    VulkanRowSubmitter::computeRows(session, *this, 0, outputHeight);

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
