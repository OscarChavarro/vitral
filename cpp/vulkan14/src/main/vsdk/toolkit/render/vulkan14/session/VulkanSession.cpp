#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"
#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanRayTracingExtensions.h"

VulkanSession::VulkanSession()
    : accelerationStructureFeatures{
          VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR},
      rayTracingPipelineFeatures{
          VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR},
      pipelineCache(VK_NULL_HANDLE), initialized(false), rayTracingEnabled(false)
{
}

VulkanSession::~VulkanSession()
{
    destroy();
}

bool
VulkanSession::findDevice(
    const VulkanContextCreateInfo &info, bool withRayTracing, uint32_t &outDevice)
{
    java::ArrayList<uint32_t> candidates;
    context.getCompatibleDevices(info, candidates);
    for (long int i = 0; i < candidates.size(); i++) {
        const uint32_t device = candidates.get(i);
        // A software device is slower than the raytracer of the CPU, and a
        // portability implementation has no ray tracing pipelines
        if (context.isCpuDevice(device) ||
            (withRayTracing &&
                context.deviceHasExtension(device, VulkanPortabilitySubset::EXTENSION_NAME))) {
            continue;
        }
        outDevice = device;
        return true;
    }
    return false;
}

bool
VulkanSession::init(bool isRayTracingWanted)
{
    destroy();
    VulkanContextCreateInfo rayTracingInfo;
    rayTracingInfo.addDeviceExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME, false,
        &accelerationStructureFeatures);
    rayTracingInfo.addDeviceExtension(
        VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME, false, &rayTracingPipelineFeatures);
    rayTracingInfo.addDeviceExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME);
    VulkanContextCreateInfo computeInfo;
    portabilitySubset.requestOptional(computeInfo);

    if (!context.initInstance(computeInfo)) {
        context.deinit();
        return false;
    }
    uint32_t device = 0;
    rayTracingEnabled = isRayTracingWanted && findDevice(rayTracingInfo, true, device);
    if ((!rayTracingEnabled && !findDevice(computeInfo, false, device)) ||
        !context.initDevice(device, rayTracingEnabled ? rayTracingInfo : computeInfo)) {
        context.deinit();
        rayTracingEnabled = false;
        return false;
    }
    deviceName = context.getPhysicalDeviceName(device);
    VulkanRayTracingExtensions::load(context);
    allocator.init(context.vkDevice, context.vkPhysicalDevice);
    commandPool.init(context.vkDevice, getQueueFamilyIndex(),
        VK_COMMAND_POOL_CREATE_TRANSIENT_BIT, getQueue());
    VkPipelineCacheCreateInfo cacheInfo{VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO};
    if (vkCreatePipelineCache(context.vkDevice, &cacheInfo, nullptr, &pipelineCache) != VK_SUCCESS) {
        pipelineCache = VK_NULL_HANDLE;
    }
    initialized = true;
    return true;
}

void
VulkanSession::destroy()
{
    if (!initialized) {
        return;
    }
    vkDeviceWaitIdle(context.vkDevice);
    vkDestroyPipelineCache(context.vkDevice, pipelineCache, nullptr);
    pipelineCache = VK_NULL_HANDLE;
    commandPool.deinit();
    allocator.deinit();
    context.deinit();
    initialized = false;
    rayTracingEnabled = false;
}

bool
VulkanSession::isInitialized() const
{
    return initialized;
}

bool
VulkanSession::isRayTracingEnabled() const
{
    return rayTracingEnabled;
}

const java::String &
VulkanSession::getDeviceName() const
{
    return deviceName;
}

VkDevice
VulkanSession::getDevice() const
{
    return context.vkDevice;
}

VkPhysicalDevice
VulkanSession::getPhysicalDevice() const
{
    return context.vkPhysicalDevice;
}

uint32_t
VulkanSession::getQueueFamilyIndex() const
{
    return context.contextQueueGraphicsComputeTransfer.familyIndex;
}

VkQueue
VulkanSession::getQueue() const
{
    return context.contextQueueGraphicsComputeTransfer.queue;
}

const VulkanContextPhysicalDeviceInfo &
VulkanSession::getDeviceInfo() const
{
    return context.contextPhysicalDeviceInfo;
}

VulkanResourceAllocator *
VulkanSession::getAllocator()
{
    return &allocator;
}

VulkanCommandPool &
VulkanSession::getCommandPool()
{
    return commandPool;
}

VkPipelineCache
VulkanSession::getPipelineCache() const
{
    return pipelineCache;
}

VulkanSpirvReader &
VulkanSession::getSpirvReader()
{
    return spirvReader;
}

void
VulkanSession::submitAndWait(VkCommandBuffer cmd)
{
    commandPool.submitAndWait(cmd);
    allocator.finalizeAndReleaseStaging();
}
