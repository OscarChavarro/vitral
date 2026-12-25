#ifndef __VULKAN_CONTEXT_CREATE_INFO__
#define __VULKAN_CONTEXT_CREATE_INFO__

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/context/VulkanContextCreateInfoEntry.h"

/**
Layers, extensions (each one required or optional, with its feature struct)
and instance flags used by `VulkanContext` to create the instance, select a
physical device and create the logical device. The constructor registers
`VK_KHR_portability_enumeration` as an optional instance extension, so
portability implementations such as MoltenVK are listed when present;
conformant drivers (NVIDIA, Mesa on Linux) are not affected.
*/
class VulkanContextCreateInfo {
  public:
    VulkanContextCreateInfo(bool bUseValidation = true);

    void addInstanceExtension(const char *name, bool optional = false);
    void addInstanceLayer(const char *name, bool optional = false);
    void addDeviceExtension(const char *name, bool optional = false,
        void *pFeatureStruct = nullptr, uint32_t version = 0);


    java::ArrayList<VulkanContextCreateInfoEntry> instanceLayers;
    java::ArrayList<VulkanContextCreateInfoEntry> instanceExtensions;
    java::ArrayList<VulkanContextCreateInfoEntry> deviceExtensions;
    /**
    Extra `VkInstanceCreateInfo::flags`.
    `VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR` is added by
    `VulkanContext::initInstance` by itself when
    `VK_KHR_portability_enumeration` is available (macOS / MoltenVK).
    */
    VkInstanceCreateFlags instanceCreateFlags = 0;
};

#endif
