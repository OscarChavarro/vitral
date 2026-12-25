#ifndef __VULKAN_DEBUG_UTIL__
#define __VULKAN_DEBUG_UTIL__

#include "java/lang/String.h"

#include <vulkan/vulkan_core.h>

class VulkanDebugUtil {
  public:
    VulkanDebugUtil() = default;
    VulkanDebugUtil(VkDevice device) { setup(device); }

    void setup(VkDevice device);
    void setObjectName(
        const uint64_t object, const java::String &name, VkObjectType t) const;

    void
    setObjectName(VkBuffer object, const java::String &name) const
    {
        setObjectName((uint64_t)object, name, VK_OBJECT_TYPE_BUFFER);
    }
    void
    setObjectName(VkDeviceMemory object, const java::String &name) const
    {
        setObjectName((uint64_t)object, name, VK_OBJECT_TYPE_DEVICE_MEMORY);
    }
    void
    setObjectName(VkImage object, const java::String &name) const
    {
        setObjectName((uint64_t)object, name, VK_OBJECT_TYPE_IMAGE);
    }
    void
    setObjectName(VkImageView object, const java::String &name) const
    {
        setObjectName((uint64_t)object, name, VK_OBJECT_TYPE_IMAGE_VIEW);
    }
    void
    setObjectName(VkPipeline object, const java::String &name) const
    {
        setObjectName((uint64_t)object, name, VK_OBJECT_TYPE_PIPELINE);
    }
    void
    setObjectName(VkSemaphore object, const java::String &name) const
    {
        setObjectName((uint64_t)object, name, VK_OBJECT_TYPE_SEMAPHORE);
    }
    void
    setObjectName(VkSwapchainKHR object, const java::String &name) const
    {
        setObjectName((uint64_t)object, name, VK_OBJECT_TYPE_SWAPCHAIN_KHR);
    }

    void
    setObjectName(VkAccelerationStructureKHR object, const java::String &name) const
    {
        setObjectName(
            (uint64_t)object, name, VK_OBJECT_TYPE_ACCELERATION_STRUCTURE_KHR);
    }

    void beginLabel(VkCommandBuffer cmdBuf, const java::String &label);
    void endLabel(VkCommandBuffer cmdBuf);

  protected:
    VkDevice vkDevice{VK_NULL_HANDLE};
    static bool enabled;

    static PFN_vkCmdBeginDebugUtilsLabelEXT beginDebugUtilsLabel;
    static PFN_vkCmdEndDebugUtilsLabelEXT endDebugUtilsLabel;
    static PFN_vkSetDebugUtilsObjectNameEXT setDebugUtilsObjectName;
};

#define NAME_VK(_x) m_debug.setObjectName(_x, java::String(#_x))

#endif
