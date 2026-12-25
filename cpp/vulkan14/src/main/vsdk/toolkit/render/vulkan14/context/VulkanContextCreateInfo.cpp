#include "vsdk/toolkit/render/vulkan14/context/VulkanContextCreateInfo.h"

#include <cstdio>
#include <cstring>
#include "java/util/ArrayList.txx"
#include <vulkan/vulkan.h>
#include "vsdk/toolkit/render/vulkan14/context/VulkanCompatibleDeviceCandidate.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanContext.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanContextQueryHelper.h"
#include "vsdk/toolkit/render/vulkan14/debug/VulkanDeviceExtensionHeader.h"
#include "vsdk/toolkit/render/vulkan14/debug/VulkanError.h"

VulkanContextCreateInfo::VulkanContextCreateInfo(bool bUseValidation)
{
    instanceExtensions.add({VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME, true});
#ifndef NDEBUG
    instanceExtensions.add({VK_EXT_DEBUG_UTILS_EXTENSION_NAME, true});
    if (bUseValidation) {
        instanceLayers.add({"VK_LAYER_KHRONOS_validation", true});
    }
#endif
}

void
VulkanContextCreateInfo::addInstanceExtension(const char *name, bool optional)
{
    instanceExtensions.add({name, optional});
}

void
VulkanContextCreateInfo::addInstanceLayer(const char *name, bool optional)
{
    instanceLayers.add({name, optional});
}

void
VulkanContextCreateInfo::addDeviceExtension(
    const char *name, bool optional, void *pFeatureStruct, uint32_t version)
{
    deviceExtensions.add({name, optional, pFeatureStruct, version});
}
