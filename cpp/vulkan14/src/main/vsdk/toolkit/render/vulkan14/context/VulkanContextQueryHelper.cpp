
#include <cstdio>
#include <cstring>
#include "java/util/ArrayList.txx"
#include <vulkan/vulkan.h>
#include "vsdk/toolkit/render/vulkan14/context/VulkanCompatibleDeviceCandidate.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanContext.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanContextQueryHelper.h"
#include "vsdk/toolkit/render/vulkan14/debug/VulkanDeviceExtensionHeader.h"
#include "vsdk/toolkit/render/vulkan14/debug/VulkanError.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

void
VulkanContextQueryHelper::getPhysicalDevices(
    VkInstance instance, java::ArrayList<VkPhysicalDevice> &physicalDevices)
{
    uint32_t nbElems;
    physicalDevices.clear();
    VULKAN14_CHECK(vkEnumeratePhysicalDevices(instance, &nbElems, nullptr));
    for (uint32_t i = 0; i < nbElems; i++) {
        physicalDevices.add(VkPhysicalDevice{VK_NULL_HANDLE});
    }
    VULKAN14_CHECK(
        vkEnumeratePhysicalDevices(instance, &nbElems, ArrayListStorage::data(physicalDevices)));
}

void
VulkanContextQueryHelper::getInstanceLayers(
    java::ArrayList<VkLayerProperties> &layerProperties)
{
    uint32_t count;
    layerProperties.clear();
    VULKAN14_CHECK(vkEnumerateInstanceLayerProperties(&count, nullptr));
    for (uint32_t i = 0; i < count; i++) {
        layerProperties.add(VkLayerProperties{});
    }
    VULKAN14_CHECK(
        vkEnumerateInstanceLayerProperties(&count, ArrayListStorage::data(layerProperties)));
}

void
VulkanContextQueryHelper::getInstanceExtensions(
    java::ArrayList<VkExtensionProperties> &extensionProperties)
{
    uint32_t count;
    extensionProperties.clear();
    VULKAN14_CHECK(
        vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr));
    for (uint32_t i = 0; i < count; i++) {
        extensionProperties.add(VkExtensionProperties{});
    }
    VULKAN14_CHECK(vkEnumerateInstanceExtensionProperties(
        nullptr, &count, ArrayListStorage::data(extensionProperties)));
}

void
VulkanContextQueryHelper::getDeviceExtensions(VkPhysicalDevice physicalDevice,
    java::ArrayList<VkExtensionProperties> &extensionProperties)
{
    uint32_t count;
    extensionProperties.clear();
    VULKAN14_CHECK(vkEnumerateDeviceExtensionProperties(
        physicalDevice, nullptr, &count, nullptr));
    for (uint32_t i = 0; i < count; i++) {
        extensionProperties.add(VkExtensionProperties{});
    }
    VULKAN14_CHECK(vkEnumerateDeviceExtensionProperties(
        physicalDevice, nullptr, &count, ArrayListStorage::data(extensionProperties)));
}

VkResult
VulkanContextQueryHelper::fillFilteredLayerNameArray(
    java::ArrayList<java::String> &used,
    const java::ArrayList<VkLayerProperties> &properties,
    const java::ArrayList<VulkanContextCreateInfoEntry> &requested)
{
    for (long int i = 0; i < requested.size(); i++) {
        const auto itr = requested.get(i);
        bool found = false;
        for (long int j = 0; j < properties.size(); j++) {
            const auto property = properties.get(j);
            if (strcmp(itr.name.c_str(), property.layerName) == 0) {
                found = true;
                break;
            }
        }
        if (found) {
            used.add(itr.name);
        } else if (itr.optional == false) {
            return VK_ERROR_LAYER_NOT_PRESENT;
        }
    }
    return VK_SUCCESS;
}

VkResult
VulkanContextQueryHelper::fillFilteredExtensionNameArray(
    java::ArrayList<java::String> &used,
    const java::ArrayList<VkExtensionProperties> &properties,
    const java::ArrayList<VulkanContextCreateInfoEntry> &requested,
    java::ArrayList<void *> &featureStructs)
{
    for (long int i = 0; i < requested.size(); i++) {
        const auto itr = requested.get(i);
        bool found = false;
        for (long int j = 0; j < properties.size(); j++) {
            const auto property = properties.get(j);
            if (strcmp(itr.name.c_str(), property.extensionName) == 0 &&
                (itr.version == 0 || itr.version == property.specVersion)) {
                found = true;
                break;
            }
        }
        if (found) {
            used.add(itr.name);
            if (itr.pFeatureStruct) {
                featureStructs.add(itr.pFeatureStruct);
            }
        } else if (!itr.optional) {
            return VK_ERROR_EXTENSION_NOT_PRESENT;
        }
    }
    return VK_SUCCESS;
}

void
VulkanContextQueryHelper::checkEntryArray(
    const java::ArrayList<VkExtensionProperties> &properties,
    const java::ArrayList<VulkanContextCreateInfoEntry> &requested,
    java::ArrayList<java::String> &missingExtensions)
{
    missingExtensions.clear();
    for (long int i = 0; i < requested.size(); i++) {
        const auto requestedExtension = requested.get(i);
        bool found = false;
        if (requestedExtension.optional) {
            continue;
        }
        for (long int j = 0; j < properties.size(); j++) {
            const auto property = properties.get(j);
            if (strcmp(requestedExtension.name.c_str(),
                    property.extensionName) == 0) {
                found = true;
                break;
            }
        }
        if (!found) {
            missingExtensions.add(requestedExtension.name);
        }
    }
}
