#ifndef __VULKAN_CONTEXT_PHYSICAL_DEVICE_INFO__
#define __VULKAN_CONTEXT_PHYSICAL_DEVICE_INFO__

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

class VulkanContextPhysicalDeviceInfo {
  public:
    VkPhysicalDeviceMemoryProperties memoryProperties{};
    java::ArrayList<VkQueueFamilyProperties> queueProperties;

    VkPhysicalDeviceFeatures features10{};
    VkPhysicalDeviceVulkan11Features features11{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
    VkPhysicalDeviceVulkan12Features features12{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    VkPhysicalDeviceVulkan13Features features13{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    VkPhysicalDeviceVulkan14Features features14{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES};

    VkPhysicalDeviceProperties properties10{};
    VkPhysicalDeviceVulkan11Properties properties11{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_PROPERTIES};
    VkPhysicalDeviceVulkan12Properties properties12{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_PROPERTIES};
    VkPhysicalDeviceVulkan13Properties properties13{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_PROPERTIES};
    /** `pCopySrcLayouts` / `pCopyDstLayouts` stay null: only the counts are
    queried */
    VkPhysicalDeviceVulkan14Properties properties14{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_PROPERTIES};
};

#endif
