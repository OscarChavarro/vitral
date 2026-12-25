
#include <cstdio>
#include <cstring>
#include <vulkan/vk_enum_string_helper.h>

#include "java/util/ArrayList.txx"
#include <vulkan/vulkan.h>
#include "vsdk/toolkit/render/vulkan14/context/VulkanCompatibleDeviceCandidate.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanContext.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanContextQueryHelper.h"
#include "vsdk/toolkit/render/vulkan14/debug/VulkanDeviceExtensionHeader.h"
#include "vsdk/toolkit/render/vulkan14/debug/VulkanError.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

bool
VulkanContext::initInstance(const VulkanContextCreateInfo &info)
{
    VkApplicationInfo applicationInfo{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    applicationInfo.pApplicationName = "nvpro-sample";
    applicationInfo.pEngineName = "nvpro-sample";
    applicationInfo.apiVersion = VK_API_VERSION_1_4;
    java::ArrayList<java::String> usedInstanceLayerNames;
    java::ArrayList<java::String> usedInstanceExtensionNames;

    {

        java::ArrayList<VkLayerProperties> layerProperties;
        VulkanContextQueryHelper::getInstanceLayers(layerProperties);

        if (VulkanContextQueryHelper::fillFilteredLayerNameArray(
                usedInstanceLayerNames, layerProperties, info.instanceLayers) !=
            VK_SUCCESS) {
            return false;
        }
    }

    {

        java::ArrayList<VkExtensionProperties> extensionProperties;
        VulkanContextQueryHelper::getInstanceExtensions(extensionProperties);

        java::ArrayList<void *> featureStructs;
        if (VulkanContextQueryHelper::fillFilteredExtensionNameArray(
                usedInstanceExtensionNames, extensionProperties,
                info.instanceExtensions, featureStructs) != VK_SUCCESS) {
            return false;
        }
    }

    java::ArrayList<const char *> usedInstanceLayers;
    java::ArrayList<const char *> usedInstanceExtensions;
    for (long int i = 0; i < usedInstanceExtensionNames.size(); i++) {
        usedInstanceExtensions.add(usedInstanceExtensionNames.get(i).c_str());
    }
    for (long int i = 0; i < usedInstanceLayerNames.size(); i++) {
        usedInstanceLayers.add(usedInstanceLayerNames.get(i).c_str());
    }

    VkInstanceCreateInfo instanceCreateInfo{
        VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    instanceCreateInfo.flags = info.instanceCreateFlags;
    // Portability implementations (MoltenVK) are only enumerated when the
    // extension is enabled and the flag is set; the flag without the
    // extension is invalid usage, so it follows the filtered list.
    if (containsName(usedInstanceExtensionNames,
            VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME)) {
        instanceCreateInfo.flags |=
            VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
    }
    instanceCreateInfo.pApplicationInfo = &applicationInfo;
    instanceCreateInfo.enabledExtensionCount =
        static_cast<uint32_t>(usedInstanceExtensions.size());
    instanceCreateInfo.ppEnabledExtensionNames = ArrayListStorage::data(usedInstanceExtensions);
    instanceCreateInfo.enabledLayerCount =
        static_cast<uint32_t>(usedInstanceLayers.size());
    instanceCreateInfo.ppEnabledLayerNames = ArrayListStorage::data(usedInstanceLayers);

    // A machine without drivers is not an error of the program
    const VkResult result = vkCreateInstance(&instanceCreateInfo, nullptr, &vkInstance);
    if (result != VK_SUCCESS) {
        fprintf(stderr, "No Vulkan instance: %s\n", string_VkResult(result));
        vkInstance = VK_NULL_HANDLE;
        return false;
    }
    enabledInstanceExtensions.clear();
    for (long int i = 0; i < usedInstanceExtensionNames.size(); i++) {
        enabledInstanceExtensions.add(usedInstanceExtensionNames.get(i));
    }

    return true;
}

void
VulkanContext::initQueueList(java::ArrayList<VulkanContextQueueScore> &list) const
{
    for (uint32_t qF = 0; qF < contextPhysicalDeviceInfo.queueProperties.size(); ++qF) {
        const auto queueFamily = contextPhysicalDeviceInfo.queueProperties.get(qF);
        VulkanContextQueueScore score;
        score.familyIndex = qF;
        score.queueIndex = 0;

        for (uint32_t i = 0; i < 32; i++) {
            if (queueFamily.queueFlags & (1 << i)) {
                score.score++;
            }
        }
        for (uint32_t qI = 0; qI < queueFamily.queueCount; ++qI) {
            score.queueIndex = qI;

            list.add(score);
        }
    }

    for (long int i = 0; i < list.size(); i++) {
        for (long int j = i + 1; j < list.size(); j++) {
            const VulkanContextQueueScore lhs = list.get(i);
            const VulkanContextQueueScore rhs = list.get(j);
            const bool shouldSwap = (rhs.score < lhs.score) ||
                                    (rhs.score == lhs.score &&
                                        rhs.queueIndex < lhs.queueIndex);
            if (shouldSwap) {
                list.set(i, rhs);
                list.set(j, lhs);
            }
        }
    }
}

VulkanContextQueueScore
VulkanContext::removeQueueListItem(java::ArrayList<VulkanContextQueueScore> &list, VkQueueFlags needFlags) const
{
    for (uint32_t q = 0; q < list.size(); ++q) {
        const VulkanContextQueueScore &score = list.get(q);
        const auto family =
            contextPhysicalDeviceInfo.queueProperties.get(score.familyIndex);
        if ((family.queueFlags & needFlags) == needFlags) {
            VulkanContextQueueScore queue = score;
            queue.familyIndex = score.familyIndex;
            queue.queueIndex = score.queueIndex;

            list.remove(q);
            return queue;
        }
    }

    return {};
}

bool
VulkanContext::initDevice(uint32_t deviceIndex, const VulkanContextCreateInfo &info)
{
    if (!(vkInstance != nullptr)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    java::ArrayList<VkPhysicalDevice> physicalDevices;
    VulkanContextQueryHelper::getPhysicalDevices(vkInstance, physicalDevices);
    if (!(deviceIndex < static_cast<uint32_t>(physicalDevices.size()))) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    vkPhysicalDevice = physicalDevices.get(deviceIndex);

    initPhysicalInfo(contextPhysicalDeviceInfo, vkPhysicalDevice);

    java::ArrayList<VkDeviceQueueCreateInfo> queueCreateInfos;
    VulkanContextQueueScore selectedQueue{};
    {
        java::ArrayList<VulkanContextQueueScore> queueScoresTemp;
        initQueueList(queueScoresTemp);

        java::ArrayList<uint32_t> queueFamilyCounts;
        for (long int i = 0; i < contextPhysicalDeviceInfo.queueProperties.size();
             i++) {
            queueFamilyCounts.add(0);
        }

        {
            VulkanContextQueueScore queue = removeQueueListItem(
                queueScoresTemp, VulkanContextQueryHelper::kDefaultQueueGCT);
            if (!queue.score) {
                return false;
            }
            selectedQueue = queue;
            queueFamilyCounts.get(queue.familyIndex)++;
        }

        for (uint32_t i = 0; i < contextPhysicalDeviceInfo.queueProperties.size(); ++i) {
            if (queueFamilyCounts.get(i)) {
                VkDeviceQueueCreateInfo queueInfo{
                    VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
                queueInfo.queueFamilyIndex = i;
                queueInfo.queueCount = queueFamilyCounts.get(i);
                static const float queuePriority = 1.0f;
                queueInfo.pQueuePriorities = &queuePriority;

                queueCreateInfos.add(queueInfo);
            }
        }
    }

    VkDeviceCreateInfo deviceCreateInfo{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    deviceCreateInfo.queueCreateInfoCount = (uint32_t)queueCreateInfos.size();
    deviceCreateInfo.pQueueCreateInfos = ArrayListStorage::data(queueCreateInfos);

    VkPhysicalDeviceFeatures2 features2{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    java::ArrayList<void *> featureStructs;
    java::ArrayList<java::String> usedDeviceExtensionNames;

    features2.features = contextPhysicalDeviceInfo.features10;
    features2.pNext = &contextPhysicalDeviceInfo.features11;
    contextPhysicalDeviceInfo.features11.pNext = &contextPhysicalDeviceInfo.features12;
    contextPhysicalDeviceInfo.features12.pNext = &contextPhysicalDeviceInfo.features13;
    contextPhysicalDeviceInfo.features13.pNext = &contextPhysicalDeviceInfo.features14;
    contextPhysicalDeviceInfo.features14.pNext = nullptr;
    contextPhysicalDeviceInfo.features13.dynamicRendering = VK_TRUE;

    java::ArrayList<VkExtensionProperties> extensionProperties;
    VulkanContextQueryHelper::getDeviceExtensions(vkPhysicalDevice, extensionProperties);

    if (VulkanContextQueryHelper::fillFilteredExtensionNameArray(
            usedDeviceExtensionNames, extensionProperties,
            info.deviceExtensions, featureStructs) != VK_SUCCESS) {
        deinit();
        return false;
    }

    if (featureStructs.size() != 0) {

        for (long int i = 0; i < featureStructs.size(); i++) {
            auto *header =
                reinterpret_cast<VulkanDeviceExtensionHeader *>(featureStructs.get(i));
            header->pNext =
                i < featureStructs.size() - 1 ? featureStructs.get(i + 1) : nullptr;
        }

        VulkanDeviceExtensionHeader *lastCoreFeature =
            (VulkanDeviceExtensionHeader *)&features2;
        while (lastCoreFeature->pNext != nullptr) {
            lastCoreFeature = (VulkanDeviceExtensionHeader *)lastCoreFeature->pNext;
        }
        lastCoreFeature->pNext = featureStructs.get(0);

        vkGetPhysicalDeviceFeatures2(vkPhysicalDevice, &features2);
    }

    features2.features.robustBufferAccess = VK_FALSE;

    java::ArrayList<const char *> usedDeviceExtensions;
    for (long int i = 0; i < usedDeviceExtensionNames.size(); i++) {
        usedDeviceExtensions.add(usedDeviceExtensionNames.get(i).c_str());
    }

    deviceCreateInfo.enabledExtensionCount =
        static_cast<uint32_t>(usedDeviceExtensions.size());
    deviceCreateInfo.ppEnabledExtensionNames = ArrayListStorage::data(usedDeviceExtensions);

    deviceCreateInfo.pEnabledFeatures = nullptr;
    deviceCreateInfo.pNext = &features2;

    VkResult result =
        vkCreateDevice(vkPhysicalDevice, &deviceCreateInfo, nullptr, &vkDevice);

    if (result != VK_SUCCESS) {
        deinit();
        return false;
    }

    enabledDeviceExtensions.clear();
    for (long int i = 0; i < usedDeviceExtensionNames.size(); i++) {
        enabledDeviceExtensions.add(usedDeviceExtensionNames.get(i));
    }
    // Entry points of device extensions are not loaded here: the package
    // that uses them does it (for ray tracing,
    // VulkanRayTracingExtensions::load(context) after initDevice), so the
    // context does not depend on any of them.

    contextQueueGraphicsComputeTransfer.familyIndex = selectedQueue.familyIndex;
    contextQueueGraphicsComputeTransfer.queueIndex = selectedQueue.queueIndex;
    vkGetDeviceQueue(vkDevice, contextQueueGraphicsComputeTransfer.familyIndex, contextQueueGraphicsComputeTransfer.queueIndex,
        &contextQueueGraphicsComputeTransfer.queue);

    return true;
}

void
VulkanContext::deinit()
{
    if (vkDevice) {
        VULKAN14_CHECK(vkDeviceWaitIdle(vkDevice));

        vkDestroyDevice(vkDevice, nullptr);
        vkDevice = VK_NULL_HANDLE;
    }
    if (vkInstance) {
        vkDestroyInstance(vkInstance, nullptr);
        vkInstance = VK_NULL_HANDLE;
    }
    enabledInstanceExtensions.clear();
    enabledDeviceExtensions.clear();
}

bool
VulkanContext::containsName(
    const java::ArrayList<java::String> &names, const char *name)
{
    for (long int i = 0; i < names.size(); i++) {
        if (strcmp(names.get(i).c_str(), name) == 0) {
            return true;
        }
    }
    return false;
}

uint32_t
VulkanContext::getPhysicalDeviceCount() const
{
    java::ArrayList<VkPhysicalDevice> physicalDevices;
    VulkanContextQueryHelper::getPhysicalDevices(vkInstance, physicalDevices);
    return static_cast<uint32_t>(physicalDevices.size());
}

java::String
VulkanContext::getPhysicalDeviceName(uint32_t deviceIndex) const
{
    java::ArrayList<VkPhysicalDevice> physicalDevices;
    VulkanContextQueryHelper::getPhysicalDevices(vkInstance, physicalDevices);
    if (deviceIndex >= static_cast<uint32_t>(physicalDevices.size())) {
        return java::String("");
    }
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(physicalDevices.get(deviceIndex), &props);
    return java::String(props.deviceName);
}

bool
VulkanContext::deviceHasExtension(uint32_t deviceIndex, const char *name) const
{
    java::ArrayList<VkPhysicalDevice> physicalDevices;
    VulkanContextQueryHelper::getPhysicalDevices(vkInstance, physicalDevices);
    if (deviceIndex >= static_cast<uint32_t>(physicalDevices.size())) {
        return false;
    }
    return deviceHasExtension(physicalDevices.get(deviceIndex), name);
}

bool
VulkanContext::deviceHasExtension(VkPhysicalDevice physicalDevice, const char *name)
{
    java::ArrayList<VkExtensionProperties> extensionProperties;
    VulkanContextQueryHelper::getDeviceExtensions(physicalDevice, extensionProperties);
    for (long int i = 0; i < extensionProperties.size(); i++) {
        if (strcmp(extensionProperties.get(i).extensionName, name) == 0) {
            return true;
        }
    }
    return false;
}

bool
VulkanContext::isCpuDevice(uint32_t deviceIndex) const
{
    java::ArrayList<VkPhysicalDevice> physicalDevices;
    VulkanContextQueryHelper::getPhysicalDevices(vkInstance, physicalDevices);
    if (deviceIndex >= static_cast<uint32_t>(physicalDevices.size())) {
        return false;
    }
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(physicalDevices.get(deviceIndex), &props);
    return props.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU;
}

int
VulkanContext::deviceTypeRank(VkPhysicalDeviceType type)
{
    switch (type) {
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
        return 4;
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
        return 3;
    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
        return 2;
    case VK_PHYSICAL_DEVICE_TYPE_CPU:
        return 0;
    default:
        return 1;
    }
}

bool
VulkanContext::isInstanceExtensionEnabled(const char *name) const
{
    return containsName(enabledInstanceExtensions, name);
}

bool
VulkanContext::isDeviceExtensionEnabled(const char *name) const
{
    return containsName(enabledDeviceExtensions, name);
}

const java::ArrayList<java::String> &
VulkanContext::getEnabledDeviceExtensions() const
{
    return enabledDeviceExtensions;
}

void
VulkanContext::initPhysicalInfo(
    VulkanContextPhysicalDeviceInfo &info, VkPhysicalDevice physicalDevice)
{
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &info.memoryProperties);
    uint32_t count;
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &count, nullptr);
    info.queueProperties.clear();
    for (uint32_t i = 0; i < count; i++) {
        info.queueProperties.add(VkQueueFamilyProperties{});
    }
    vkGetPhysicalDeviceQueueFamilyProperties(
        physicalDevice, &count, ArrayListStorage::data(info.queueProperties));

    VkPhysicalDeviceFeatures2 features2{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    VkPhysicalDeviceProperties2 properties2{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    features2.pNext = &info.features11;
    info.features11.pNext = &info.features12;
    info.features12.pNext = &info.features13;
    info.features13.pNext = &info.features14;
    info.features14.pNext = nullptr;

    info.properties12.driverID = VK_DRIVER_ID_NVIDIA_PROPRIETARY;
    info.properties12.supportedDepthResolveModes = VK_RESOLVE_MODE_MAX_BIT;
    info.properties12.supportedStencilResolveModes = VK_RESOLVE_MODE_MAX_BIT;

    properties2.pNext = &info.properties11;
    info.properties11.pNext = &info.properties12;
    info.properties12.pNext = &info.properties13;
    info.properties13.pNext = &info.properties14;
    info.properties14.pNext = nullptr;

    vkGetPhysicalDeviceFeatures2(physicalDevice, &features2);
    vkGetPhysicalDeviceProperties2(physicalDevice, &properties2);

    info.properties10 = properties2.properties;
    info.features10 = features2.features;
}

void
VulkanContext::getCompatibleDevices(
    const VulkanContextCreateInfo &info, java::ArrayList<uint32_t> &sortedDevices)
{
    if (!(vkInstance != nullptr)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    java::ArrayList<VulkanCompatibleDeviceCandidate> compatibleDevices;
    sortedDevices.clear();
    java::ArrayList<VkPhysicalDevice> physicalDevices;
    VulkanContextQueryHelper::getPhysicalDevices(vkInstance, physicalDevices);
    const uint32_t nbElems = static_cast<uint32_t>(physicalDevices.size());

    uint32_t compatible = 0;
    for (uint32_t elemId = 0; elemId < nbElems; elemId++) {
        VkPhysicalDevice physicalDevice = physicalDevices.get(elemId);

        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(physicalDevice, &props);
        if (props.apiVersion < VK_API_VERSION_1_4) {
            fprintf(stderr,
                "Rejected GPU '%s': it supports Vulkan %u.%u, 1.4 is required\n",
                props.deviceName, VK_API_VERSION_MAJOR(props.apiVersion),
                VK_API_VERSION_MINOR(props.apiVersion));
            continue;
        }
        VkPhysicalDeviceFeatures2 features2{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan13Features features13{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        features2.pNext = &features13;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &features2);
        if (features13.dynamicRendering != VK_TRUE) {
            fprintf(stderr,
                "Rejected GPU '%s': dynamic rendering is not supported\n",
                props.deviceName);
            continue;
        }

        java::ArrayList<VkExtensionProperties> extensionProperties;
        VulkanContextQueryHelper::getDeviceExtensions(physicalDevice, extensionProperties);
        java::ArrayList<java::String> missingExtensions;
        VulkanContextQueryHelper::checkEntryArray(
            extensionProperties, info.deviceExtensions, missingExtensions);

        if (missingExtensions.size() == 0) {
            VulkanCompatibleDeviceCandidate candidate;
            candidate.typeRank = deviceTypeRank(props.deviceType);
            candidate.deviceIndex = elemId;
            compatibleDevices.add(candidate);
            compatible++;
        }
    }

    if (compatible <= 0) {
    }

    // Stable insertion sort by type rank: devices of the same type keep the
    // loader enumeration order.
    for (long int i = 1; i < compatibleDevices.size(); i++) {
        const auto current = compatibleDevices.get(i);
        long int j = i - 1;
        while (j >= 0 && compatibleDevices.get(j).typeRank < current.typeRank) {
            compatibleDevices.set(j + 1, compatibleDevices.get(j));
            j--;
        }
        compatibleDevices.set(j + 1, current);
    }
    for (long int i = 0; i < compatibleDevices.size(); i++) {
        sortedDevices.add(compatibleDevices.get(i).deviceIndex);
    }
}
