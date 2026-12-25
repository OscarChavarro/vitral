#ifndef __VULKAN_CONTEXT_QUERY_HELPER__
#define __VULKAN_CONTEXT_QUERY_HELPER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/context/VulkanContextCreateInfoEntry.h"

class VulkanContextQueryHelper {
  public:
    static constexpr VkQueueFlags kDefaultQueueGCT =
        VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT;

    static void getPhysicalDevices(
        VkInstance instance, java::ArrayList<VkPhysicalDevice> &physicalDevices);
    static void getInstanceLayers(
        java::ArrayList<VkLayerProperties> &layerProperties);
    static void getInstanceExtensions(
        java::ArrayList<VkExtensionProperties> &extensionProperties);
    static void getDeviceExtensions(VkPhysicalDevice physicalDevice,
        java::ArrayList<VkExtensionProperties> &extensionProperties);

    static VkResult fillFilteredLayerNameArray(
        java::ArrayList<java::String> &used,
        const java::ArrayList<VkLayerProperties> &properties,
        const java::ArrayList<VulkanContextCreateInfoEntry> &requested);

    static VkResult fillFilteredExtensionNameArray(
        java::ArrayList<java::String> &used,
        const java::ArrayList<VkExtensionProperties> &properties,
        const java::ArrayList<VulkanContextCreateInfoEntry> &requested,
        java::ArrayList<void *> &featureStructs);

    static void checkEntryArray(
        const java::ArrayList<VkExtensionProperties> &properties,
        const java::ArrayList<VulkanContextCreateInfoEntry> &requested,
        java::ArrayList<java::String> &missingExtensions);
};

#endif
