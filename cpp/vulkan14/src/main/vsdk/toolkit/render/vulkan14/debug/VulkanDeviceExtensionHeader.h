#ifndef __VULKAN_DEVICE_EXTENSION_HEADER__
#define __VULKAN_DEVICE_EXTENSION_HEADER__

#include <vulkan/vulkan_core.h>

class VulkanDeviceExtensionHeader {
  public:
    VkStructureType sType;
    void *pNext;
};

#endif
