#include "vsdk/toolkit/render/vulkan14/command/VulkanCommandPool.h"
#include "vsdk/toolkit/render/vulkan14/image/VulkanImages.h"
#include "vsdk/toolkit/render/vulkan14/image/VulkanOffscreenRenderTarget.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"

VulkanOffscreenRenderTarget::VulkanOffscreenRenderTarget()
    : vkDevice(VK_NULL_HANDLE), queueFamilyIndex(0), resourceAllocator(nullptr),
      colorFormat(VK_FORMAT_R32G32B32A32_SFLOAT), depthFormat(VK_FORMAT_UNDEFINED),
      colorUsage(DEFAULT_COLOR_USAGE), depthEnabled(true)
{
    extent.width = 0;
    extent.height = 0;
}

void
VulkanOffscreenRenderTarget::init(VkDevice device,
    VkPhysicalDevice physicalDevice, uint32_t inQueueFamilyIndex,
    VulkanResourceAllocator *allocator, VkFormat inColorFormat, bool withDepth,
    VkImageUsageFlags inColorUsage)
{
    vkDevice = device;
    queueFamilyIndex = inQueueFamilyIndex;
    resourceAllocator = allocator;
    colorFormat = inColorFormat;
    colorUsage = inColorUsage;
    depthEnabled = withDepth;
    depthFormat = withDepth ? findDepthFormat(physicalDevice) : VK_FORMAT_UNDEFINED;
}

void
VulkanOffscreenRenderTarget::create(const VkExtent2D &size)
{
    destroy();
    extent = size;

    VkImageCreateInfo colorCreateInfo =
        VulkanImages::makeImage2DCreateInfo(size, colorFormat, colorUsage);
    VulkanImageResource colorImage = resourceAllocator->createImage(colorCreateInfo);
    VkImageViewCreateInfo colorViewInfo =
        VulkanImages::makeImageViewCreateInfo(colorImage.image, colorCreateInfo);
    VkSamplerCreateInfo sampler{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    color = resourceAllocator->createTexture(colorImage, colorViewInfo, sampler);
    color.descriptor.imageLayout = VK_IMAGE_LAYOUT_GENERAL;

    if (depthEnabled) {
        VkImageCreateInfo depthCreateInfo = VulkanImages::makeImage2DCreateInfo(
            size, depthFormat, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
        VulkanImageResource depthImage = resourceAllocator->createImage(depthCreateInfo);
        VkImageViewCreateInfo depthViewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        depthViewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        depthViewInfo.format = depthFormat;
        depthViewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
        depthViewInfo.subresourceRange.baseMipLevel = 0;
        depthViewInfo.subresourceRange.levelCount = 1;
        depthViewInfo.subresourceRange.baseArrayLayer = 0;
        depthViewInfo.subresourceRange.layerCount = 1;
        depthViewInfo.image = depthImage.image;
        depth = resourceAllocator->createTexture(depthImage, depthViewInfo);
    }

    VulkanCommandPool commandPool(vkDevice, queueFamilyIndex);
    VkCommandBuffer cmd = commandPool.createCommandBuffer();
    VulkanImages::cmdBarrierImageLayout(cmd, color.image,
        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    if (depthEnabled) {
        VulkanImages::cmdBarrierImageLayout(cmd, depth.image,
            VK_IMAGE_LAYOUT_UNDEFINED,
            VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            VK_IMAGE_ASPECT_DEPTH_BIT);
    }
    commandPool.submitAndWait(cmd);
}

void
VulkanOffscreenRenderTarget::destroy()
{
    if (resourceAllocator == nullptr) {
        return;
    }
    resourceAllocator->destroy(color);
    resourceAllocator->destroy(depth);
}

const VulkanTextureResource &
VulkanOffscreenRenderTarget::getColor() const
{
    return color;
}

const VulkanTextureResource &
VulkanOffscreenRenderTarget::getDepth() const
{
    return depth;
}

VkFormat
VulkanOffscreenRenderTarget::getColorFormat() const
{
    return colorFormat;
}

VkFormat
VulkanOffscreenRenderTarget::getDepthFormat() const
{
    return depthFormat;
}

VkExtent2D
VulkanOffscreenRenderTarget::getExtent() const
{
    return extent;
}

VkFormat
VulkanOffscreenRenderTarget::findDepthFormat(VkPhysicalDevice physicalDevice)
{
    static const VkFormat candidates[] = {VK_FORMAT_X8_D24_UNORM_PACK32,
        VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D32_SFLOAT,
        VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D16_UNORM,
        VK_FORMAT_D16_UNORM_S8_UINT};
    const int count = sizeof(candidates) / sizeof(candidates[0]);
    for (int i = 0; i < count; i++) {
        VkFormatProperties properties;
        vkGetPhysicalDeviceFormatProperties(
            physicalDevice, candidates[i], &properties);
        if ((properties.optimalTilingFeatures &
                VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0) {
            return candidates[i];
        }
    }
    return VK_FORMAT_UNDEFINED;
}
