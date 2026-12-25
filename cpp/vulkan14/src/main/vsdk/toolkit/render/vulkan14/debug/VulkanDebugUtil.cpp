
#include "vsdk/toolkit/render/vulkan14/debug/VulkanDebugUtil.h"

bool VulkanDebugUtil::enabled = false;

PFN_vkCmdBeginDebugUtilsLabelEXT VulkanDebugUtil::beginDebugUtilsLabel =
    nullptr;
PFN_vkCmdEndDebugUtilsLabelEXT VulkanDebugUtil::endDebugUtilsLabel =
    nullptr;
PFN_vkSetDebugUtilsObjectNameEXT VulkanDebugUtil::setDebugUtilsObjectName =
    nullptr;

void
VulkanDebugUtil::setup(VkDevice device)
{
    vkDevice = device;
    enabled = false;
}

void
VulkanDebugUtil::setObjectName(
    const uint64_t object, const java::String &name, VkObjectType t) const
{
    if (enabled) {
        VkDebugUtilsObjectNameInfoEXT s{
            VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT, nullptr, t,
            object, name.c_str()};
        setDebugUtilsObjectName(vkDevice, &s);
    }
}

void
VulkanDebugUtil::beginLabel(VkCommandBuffer cmdBuf, const java::String &label)
{
    if (enabled) {
        VkDebugUtilsLabelEXT s{VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT, nullptr,
            label.c_str(), {1.0f, 1.0f, 1.0f, 1.0f}};
        beginDebugUtilsLabel(cmdBuf, &s);
    }
}

void
VulkanDebugUtil::endLabel(VkCommandBuffer cmdBuf)
{
    if (enabled) {
        endDebugUtilsLabel(cmdBuf);
    }
}
