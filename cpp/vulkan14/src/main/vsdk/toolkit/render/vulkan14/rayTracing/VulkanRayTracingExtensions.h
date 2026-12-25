#ifndef __VULKAN_RAY_TRACING_EXTENSIONS__
#define __VULKAN_RAY_TRACING_EXTENSIONS__

#include <vulkan/vulkan.h>

class VulkanContext;

/**
Entry points of the acceleration structure and ray tracing pipeline
extensions. The Vulkan loader does not export them, so this file defines
them as trampolines to the device functions; they must be loaded once the
device exists. The context does not do it (it does not know about ray
tracing): call `load(context)` after `VulkanContext::initDevice`.
*/
class VulkanRayTracingExtensions {
  public:
    /** Loads the entry points if the device enabled
    VK_KHR_acceleration_structure or VK_KHR_ray_tracing_pipeline; returns
    whether it did */
    static bool load(const VulkanContext &context);

    static void
    load(VkDevice device, PFN_vkGetDeviceProcAddr getDeviceProcAddr);
};

#endif
