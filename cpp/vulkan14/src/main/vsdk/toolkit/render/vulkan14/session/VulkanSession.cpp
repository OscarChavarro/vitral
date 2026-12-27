#include <cstdio>
#include <cstring>

#include "java/io/File.h"
#include "java/io/FileOutputStream.h"
#include "java/io/IOException.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"
#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanRayTracingExtensions.h"

VulkanSession::VulkanSession()
    : accelerationStructureFeatures{
          VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR},
      rayTracingPipelineFeatures{
          VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR},
      rayQueryFeatures{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR},
      pipelineCache(VK_NULL_HANDLE), initialized(false), rayTracingEnabled(false), memoryLimit(0)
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
        if (deviceSelector.length() > 0 && !isSelected(device)) {
            continue;
        }
        // A software device is slower than the raytracer of the CPU, and a
        // portability implementation has no ray tracing pipelines
        if ((deviceSelector.length() == 0 && context.isCpuDevice(device)) ||
            (withRayTracing &&
                context.deviceHasExtension(device, VulkanPortabilitySubset::EXTENSION_NAME))) {
            continue;
        }
        outDevice = device;
        return true;
    }
    return false;
}

void
VulkanSession::setDeviceSelector(const java::String &selector)
{
    deviceSelector = selector;
}

void
VulkanSession::setMemoryLimit(VkDeviceSize bytes)
{
    memoryLimit = bytes;
}

bool
VulkanSession::isSelected(uint32_t device) const
{
    bool isIndex = deviceSelector.length() > 0;
    for (int i = 0; i < deviceSelector.length(); i++) {
        isIndex = isIndex && deviceSelector.charAt(i) >= '0' && deviceSelector.charAt(i) <= '9';
    }
    if (isIndex) {
        return deviceSelector.equals(java::String::valueOf(static_cast<int>(device)));
    }
    return context.getPhysicalDeviceName(device).toLowerCase().indexOf(deviceSelector.toLowerCase()) >= 0;
}

bool
VulkanSession::init(bool isRayTracingWanted)
{
    destroy();
    problem = "there is no usable Vulkan 1.4 device";
    VulkanContextCreateInfo rayTracingInfo;
    rayTracingInfo.addDeviceExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME, false,
        &accelerationStructureFeatures);
    rayTracingInfo.addDeviceExtension(
        VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME, false, &rayTracingPipelineFeatures);
    rayTracingInfo.addDeviceExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME);
    rayTracingInfo.addDeviceExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME, true, &rayQueryFeatures);
    VulkanContextCreateInfo computeInfo;
    portabilitySubset.requestOptional(computeInfo);
    rayTracingInfo.addDeviceExtension(VK_EXT_MEMORY_BUDGET_EXTENSION_NAME, true);
    computeInfo.addDeviceExtension(VK_EXT_MEMORY_BUDGET_EXTENSION_NAME, true);

    if (!context.initInstance(computeInfo)) {
        context.deinit();
        return false;
    }
    uint32_t device = 0;
    rayTracingEnabled = isRayTracingWanted && findDevice(rayTracingInfo, true, device);
    if ((!rayTracingEnabled && !findDevice(computeInfo, false, device)) ||
        !context.initDevice(device, rayTracingEnabled ? rayTracingInfo : computeInfo)) {
        if (deviceSelector.length() > 0 && context.vkInstance != VK_NULL_HANDLE) {
            problem = java::String("there is no usable Vulkan 1.4 device '") + deviceSelector + "'; the machine has";
            for (uint32_t i = 0; i < context.getPhysicalDeviceCount(); i++) {
                problem = problem + (i > 0 ? ", " : " ") + java::String::valueOf(static_cast<int>(i)) + " (" +
                    context.getPhysicalDeviceName(i) + ")";
            }
        }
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
    problem = "";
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

const java::String &
VulkanSession::getProblem() const
{
    return problem;
}

const VulkanDeviceMemoryUsage &
VulkanSession::getMemoryUsage() const
{
    return allocator.getUsage();
}

VkDeviceSize
VulkanSession::getMemoryCapacity() const
{
    VkPhysicalDeviceMemoryBudgetPropertiesEXT budget{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT};
    VkPhysicalDeviceMemoryProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2};
    const bool hasBudget = context.isDeviceExtensionEnabled(VK_EXT_MEMORY_BUDGET_EXTENSION_NAME);
    if (hasBudget) {
        properties.pNext = &budget;
    }
    vkGetPhysicalDeviceMemoryProperties2(context.vkPhysicalDevice, &properties);
    // The largest heap: resizable windows to the same memory are listed too.
    // The budget is what this process may hold in all, and its usage includes
    // the memory of the driver, that the allocator does not hold
    VkDeviceSize capacity = 0;
    const VkDeviceSize committed = getMemoryUsage().getCommittedBytes();
    for (uint32_t i = 0; i < properties.memoryProperties.memoryHeapCount; i++) {
        if ((properties.memoryProperties.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) == 0) {
            continue;
        }
        VkDeviceSize available = properties.memoryProperties.memoryHeaps[i].size;
        if (hasBudget) {
            const VkDeviceSize usage = budget.heapUsage[i];
            const VkDeviceSize driver = usage > committed ? usage - committed : 0;
            available = budget.heapBudget[i] > driver ? budget.heapBudget[i] - driver : 0;
        }
        capacity = capacity > available ? capacity : available;
    }
    return memoryLimit > 0 && memoryLimit < capacity ? memoryLimit : capacity;
}

bool
VulkanSession::hasMemoryFor(VkDeviceSize bytes)
{
    const VkDeviceSize capacity = getMemoryCapacity();
    const VkDeviceSize held = getMemoryUsage().getRequestedBytes();
    if (held <= capacity && bytes <= capacity - held) {
        return true;
    }
    problem = java::String("it needs ") + VulkanDeviceMemoryUsage::toMegabytes(bytes) +
        " of device memory and there are " +
        VulkanDeviceMemoryUsage::toMegabytes(capacity > held ? capacity - held : 0) + " available" +
        (memoryLimit > 0 && memoryLimit == capacity ? " below the limit of " +
            VulkanDeviceMemoryUsage::toMegabytes(memoryLimit) : java::String());
    return false;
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

bool
VulkanSession::isRayQueryEnabled() const
{
    return rayTracingEnabled && context.isDeviceExtensionEnabled(VK_KHR_RAY_QUERY_EXTENSION_NAME) &&
        rayQueryFeatures.rayQuery == VK_TRUE;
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

bool
VulkanSession::loadPipelineCache(const java::String &path)
{
    java::ArrayList<uint8_t> content;
    if (pipelineCache == VK_NULL_HANDLE || !VulkanSpirvReader::readBinaryFile(path, content) ||
        content.size() < static_cast<long int>(sizeof(VkPipelineCacheHeaderVersionOne))) {
        return false;
    }
    VkPipelineCacheHeaderVersionOne header;
    memcpy(&header, &content.get(0), sizeof(header));
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(context.vkPhysicalDevice, &properties);
    if (header.vendorID != properties.vendorID || header.deviceID != properties.deviceID ||
        memcmp(header.pipelineCacheUUID, properties.pipelineCacheUUID, VK_UUID_SIZE) != 0) {
        return false;
    }
    VkPipelineCacheCreateInfo cacheInfo{VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO};
    cacheInfo.initialDataSize = static_cast<size_t>(content.size());
    cacheInfo.pInitialData = &content.get(0);
    VkPipelineCache loaded = VK_NULL_HANDLE;
    if (vkCreatePipelineCache(context.vkDevice, &cacheInfo, nullptr, &loaded) != VK_SUCCESS) {
        return false;
    }
    const bool isMerged = vkMergePipelineCaches(context.vkDevice, pipelineCache, 1, &loaded) == VK_SUCCESS;
    vkDestroyPipelineCache(context.vkDevice, loaded, nullptr);
    return isMerged;
}

bool
VulkanSession::savePipelineCache(const java::String &path) const
{
    size_t size = 0;
    if (pipelineCache == VK_NULL_HANDLE ||
        vkGetPipelineCacheData(context.vkDevice, pipelineCache, &size, nullptr) != VK_SUCCESS || size == 0) {
        return false;
    }
    java::ArrayList<uint8_t> content;
    for (size_t i = 0; i < size; i++) {
        content.add(0);
    }
    if (vkGetPipelineCacheData(context.vkDevice, pipelineCache, &size, &content.get(0)) != VK_SUCCESS) {
        return false;
    }
    char suffix[32];
    snprintf(suffix, sizeof(suffix), ".%lld", static_cast<long long>(java::System::nanoTime()));
    const java::String temporaryPath = path + suffix;
    try {
        java::FileOutputStream output(temporaryPath.c_str());
        output.write(&content.get(0), 0, static_cast<int>(size));
        output.close();
    }
    catch (const java::IOException &) {
        // The programs work without the saved cache
        return false;
    }
    const java::File written(temporaryPath);
    return written.exists() && written.renameTo(java::File(path));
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
