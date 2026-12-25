#ifndef __VULKAN_IMAGES__
#define __VULKAN_IMAGES__

#include "vsdk/toolkit/render/vulkan14/common/VulkanUnsignedMath.h"
#include <vulkan/vulkan_core.h>

class VulkanImages {
  public:

    static VkImageMemoryBarrier makeImageMemoryBarrier(VkImage image,
        VkAccessFlags srcAccess, VkAccessFlags dstAccess, VkImageLayout oldLayout,
        VkImageLayout newLayout,
        VkImageAspectFlags aspectMask = VK_IMAGE_ASPECT_COLOR_BIT);

    static uint32_t
    mipLevels(VkExtent2D extent)
    {
        return VulkanUnsignedMath::floorLog2(
                   VulkanUnsignedMath::max(extent.width, extent.height)) + 1;
    }

    static uint32_t
    mipLevels(VkExtent3D extent)
    {
        return VulkanUnsignedMath::floorLog2(
                   VulkanUnsignedMath::max(extent.width, extent.height)) + 1;
    }

    static VkAccessFlags accessFlagsForImageLayout(VkImageLayout layout);
    static VkPipelineStageFlags pipelineStageForLayout(VkImageLayout layout);

    static void cmdBarrierImageLayout(VkCommandBuffer cmdbuffer, VkImage image,
        VkImageLayout oldImageLayout, VkImageLayout newImageLayout,
        const VkImageSubresourceRange &subresourceRange);

    static void cmdBarrierImageLayout(VkCommandBuffer cmdbuffer, VkImage image,
        VkImageLayout oldImageLayout, VkImageLayout newImageLayout,
        VkImageAspectFlags aspectMask);

    static void
    cmdBarrierImageLayout(VkCommandBuffer cmdbuffer, VkImage image,
        VkImageLayout oldImageLayout, VkImageLayout newImageLayout)
    {
        cmdBarrierImageLayout(cmdbuffer, image, oldImageLayout, newImageLayout,
            VK_IMAGE_ASPECT_COLOR_BIT);
    }

    static VkImageCreateInfo makeImage2DCreateInfo(const VkExtent2D &size,
        VkFormat format = VK_FORMAT_R8G8B8A8_UNORM,
        VkImageUsageFlags usage = VK_IMAGE_USAGE_SAMPLED_BIT, bool mipmaps = false);

    static VkImageViewCreateInfo makeImageViewCreateInfo(
        VkImage image, const VkImageCreateInfo &imageInfo, bool isCube = false);

    static void cmdGenerateMipmaps(VkCommandBuffer cmdBuf, VkImage image,
        VkFormat imageFormat, const VkExtent2D &size, uint32_t levelCount,
        uint32_t layerCount = 1,
        VkImageLayout currentLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

};

#endif
