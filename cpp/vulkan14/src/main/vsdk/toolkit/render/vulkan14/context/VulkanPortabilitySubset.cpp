// The portability subset types are beta extensions: enable them in this
// translation unit only, before the first Vulkan header.
#ifndef VK_ENABLE_BETA_EXTENSIONS
#define VK_ENABLE_BETA_EXTENSIONS
#endif
#include <vulkan/vulkan.h>

#include <cstdio>
#include "vsdk/toolkit/render/vulkan14/context/VulkanContext.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanContextCreateInfo.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanPortabilitySubset.h"

const char *VulkanPortabilitySubset::EXTENSION_NAME = "VK_KHR_portability_subset";

VulkanPortabilitySubset::VulkanPortabilitySubset()
{
    VkPhysicalDevicePortabilitySubsetFeaturesKHR *subset =
        new VkPhysicalDevicePortabilitySubsetFeaturesKHR();
    subset->sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PORTABILITY_SUBSET_FEATURES_KHR;
    subset->pNext = nullptr;
    features = subset;
}

VulkanPortabilitySubset::~VulkanPortabilitySubset()
{
    delete static_cast<VkPhysicalDevicePortabilitySubsetFeaturesKHR *>(features);
    features = nullptr;
}

void
VulkanPortabilitySubset::requestOptional(VulkanContextCreateInfo &info)
{
    info.addDeviceExtension(EXTENSION_NAME, true, features);
}

bool
VulkanPortabilitySubset::isEnabled(const VulkanContext &context)
{
    return context.isDeviceExtensionEnabled(EXTENSION_NAME);
}

void
VulkanPortabilitySubset::printUnsupportedFeatures(const VulkanContext &context) const
{
    if (!isEnabled(context)) {
        return;
    }
    const VkPhysicalDevicePortabilitySubsetFeaturesKHR *f =
        static_cast<const VkPhysicalDevicePortabilitySubsetFeaturesKHR *>(features);
    struct Entry {
        const char *name;
        VkBool32 value;
    };
    const Entry entries[] = {
        {"constantAlphaColorBlendFactors", f->constantAlphaColorBlendFactors},
        {"events", f->events},
        {"imageViewFormatReinterpretation", f->imageViewFormatReinterpretation},
        {"imageViewFormatSwizzle", f->imageViewFormatSwizzle},
        {"imageView2DOn3DImage", f->imageView2DOn3DImage},
        {"multisampleArrayImage", f->multisampleArrayImage},
        {"mutableComparisonSamplers", f->mutableComparisonSamplers},
        {"pointPolygons", f->pointPolygons},
        {"samplerMipLodBias", f->samplerMipLodBias},
        {"separateStencilMaskRef", f->separateStencilMaskRef},
        {"shaderSampleRateInterpolationFunctions",
            f->shaderSampleRateInterpolationFunctions},
        {"tessellationIsolines", f->tessellationIsolines},
        {"tessellationPointMode", f->tessellationPointMode},
        {"triangleFans", f->triangleFans},
        {"vertexAttributeAccessBeyondStride", f->vertexAttributeAccessBeyondStride},
    };
    printf("%s enabled; unsupported portability features:", EXTENSION_NAME);
    int unsupported = 0;
    for (unsigned int i = 0; i < sizeof(entries) / sizeof(entries[0]); i++) {
        if (entries[i].value != VK_TRUE) {
            printf(" %s", entries[i].name);
            unsupported++;
        }
    }
    printf(unsupported == 0 ? " none\n" : "\n");
}
