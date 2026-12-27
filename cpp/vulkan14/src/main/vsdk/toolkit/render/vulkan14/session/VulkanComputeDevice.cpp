#include <cstdio>
#include <cstdlib>

#include "java/io/File.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanComputePipeline.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanComputeDevice.h"

VulkanComputeDevice::VulkanComputeDevice() : doublePrecision(false), hardwareRays(false)
{
}

bool
VulkanComputeDevice::open(bool isDoublePrecision, bool isHardwareRays,
    const java::String &shaderDirectory, const java::String &inCacheName)
{
    doublePrecision = isDoublePrecision;
    hardwareRays = isHardwareRays;
    cacheName = inCacheName;
    problem = "";
    if (!session.init(hardwareRays)) {
        problem = session.getProblem();
    }
    else if (hardwareRays && !session.isRayQueryEnabled()) {
        problem = "the device has no ray queries (VK_KHR_ray_query)";
    }
    else if (doublePrecision && !session.getDeviceInfo().features10.shaderFloat64) {
        problem = "the device has no double precision shaders";
    }
    session.getSpirvReader().addSearchPath(shaderDirectory);
    return problem.length() == 0;
}

const java::String &
VulkanComputeDevice::getProblem() const
{
    return problem;
}

bool
VulkanComputeDevice::isOpen() const
{
    return session.isInitialized();
}

bool
VulkanComputeDevice::isDoublePrecision() const
{
    return doublePrecision;
}

bool
VulkanComputeDevice::isHardwareRays() const
{
    return hardwareRays;
}

VulkanSession &
VulkanComputeDevice::getSession()
{
    return session;
}

const VulkanSession &
VulkanComputeDevice::getSession() const
{
    return session;
}

java::String
VulkanComputeDevice::getShaderFile(
    const java::String &stage, bool isDoublePrecision, bool isHardwareRays)
{
    return stage + (isHardwareRays ? ".rtx" : "") + (isDoublePrecision ? ".double.spv" : ".spv");
}

java::String
VulkanComputeDevice::getCacheDirectory() const
{
    if (cacheName.length() == 0) {
        return java::String();
    }
    const char *cache = getenv("XDG_CACHE_HOME");
    const char *home = getenv("HOME");
    java::String directory;
    if (cache != nullptr && cache[0] == '/') {
        directory = java::String(cache) + "/" + cacheName;
    }
    else if (home != nullptr && home[0] == '/') {
        directory = java::String(home) + "/.cache/" + cacheName;
    }
    else {
        return java::String();
    }
    const java::File file(directory);
    return file.isDirectory() || file.mkdirs() ? directory : java::String();
}

/** One file for each shader and values of its constants, so that a run reads
only what it needs */
java::String
VulkanComputeDevice::getCachePath(
    const java::String &shaderFile, const java::ArrayList<uint32_t> &specializationValues) const
{
    java::String path = getCacheDirectory();
    if (path.length() == 0) {
        return path;
    }
    path = path + "/vulkan-" + shaderFile;
    for (long int i = 0; i < specializationValues.size(); i++) {
        char value[16];
        snprintf(value, sizeof(value), "-%x", specializationValues.get(i));
        path = path + value;
    }
    // With a display the driver of NVIDIA compiles with other settings, and
    // rejects what it compiled without it
    const char *display = getenv("DISPLAY");
    return path + (display != nullptr && display[0] != '\0' ? "-display.bin" : ".bin");
}

bool
VulkanComputeDevice::createPipeline(VulkanComputePipeline &pipeline, const java::String &stage,
    uint32_t storageBuffers, uint32_t structureBinding, uint32_t pushConstantSize,
    const java::ArrayList<uint32_t> &specializationValues)
{
    addStorageBuffers(pipeline, storageBuffers);
    if (hardwareRays) {
        pipeline.getBindings().addBinding(structureBinding,
            VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1, VK_SHADER_STAGE_COMPUTE_BIT);
    }
    return completePipeline(
        pipeline, getShaderFile(stage, doublePrecision, hardwareRays), pushConstantSize, specializationValues);
}

bool
VulkanComputeDevice::createPipelineWithoutRays(VulkanComputePipeline &pipeline, const java::String &stage,
    uint32_t storageBuffers, uint32_t pushConstantSize)
{
    addStorageBuffers(pipeline, storageBuffers);
    return completePipeline(
        pipeline, getShaderFile(stage, doublePrecision, false), pushConstantSize, java::ArrayList<uint32_t>());
}

/** The first bindings of a new pipeline */
void
VulkanComputeDevice::addStorageBuffers(VulkanComputePipeline &pipeline, uint32_t count)
{
    pipeline.reset();
    for (uint32_t i = 0; i < count; i++) {
        pipeline.getBindings().addBinding(
            i, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT);
    }
}

/** Creates a pipeline that has its bindings */
bool
VulkanComputeDevice::completePipeline(VulkanComputePipeline &pipeline, const java::String &shaderFile,
    uint32_t pushConstantSize, const java::ArrayList<uint32_t> &specializationValues)
{
    for (long int i = 0; i < specializationValues.size(); i++) {
        pipeline.addSpecializationConstant(static_cast<uint32_t>(i), specializationValues.get(i));
    }
    // The compiler of the driver may take longer than the image
    const java::String cachePath = getCachePath(shaderFile, specializationValues);
    if (cachePath.length() > 0) {
        session.loadPipelineCache(cachePath);
    }
    if (!pipeline.create(session.getDevice(), session.getPipelineCache(), session.getSpirvReader(),
            shaderFile, pushConstantSize)) {
        problem = java::String("the device does not accept ") + shaderFile;
        return false;
    }
    if (cachePath.length() > 0) {
        session.savePipelineCache(cachePath);
    }
    return true;
}
