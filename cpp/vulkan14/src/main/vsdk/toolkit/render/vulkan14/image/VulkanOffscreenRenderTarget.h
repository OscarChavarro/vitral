#ifndef __VULKAN_OFFSCREEN_RENDER_TARGET__
#define __VULKAN_OFFSCREEN_RENDER_TARGET__

#include <cstdint>
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/resource/VulkanTextureResource.h"

class VulkanResourceAllocator;

/**
Color (and optional depth) images to render into without a window: the
target of a ray tracing or compute pass (storage image), of a raster pass
(color attachment), and the input of a later pass (sampled image). The color
image is left in VK_IMAGE_LAYOUT_GENERAL, which serves the three uses.
*/
class VulkanOffscreenRenderTarget {
  public:
    static const VkImageUsageFlags DEFAULT_COLOR_USAGE =
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT |
        VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;

    VulkanOffscreenRenderTarget();

    void init(VkDevice device, VkPhysicalDevice physicalDevice,
        uint32_t queueFamilyIndex, VulkanResourceAllocator *allocator,
        VkFormat colorFormat = VK_FORMAT_R32G32B32A32_SFLOAT,
        bool withDepth = true,
        VkImageUsageFlags colorUsage = DEFAULT_COLOR_USAGE);

    /** Creates (or recreates, after a resize) the images */
    void create(const VkExtent2D &size);
    void destroy();

    const VulkanTextureResource &getColor() const;
    const VulkanTextureResource &getDepth() const;
    VkFormat getColorFormat() const;
    VkFormat getDepthFormat() const;
    VkExtent2D getExtent() const;

    /** First depth format usable as an optimal tiling attachment */
    static VkFormat findDepthFormat(VkPhysicalDevice physicalDevice);

  private:
    VkDevice vkDevice;
    uint32_t queueFamilyIndex;
    VulkanResourceAllocator *resourceAllocator;
    VkFormat colorFormat;
    VkFormat depthFormat;
    VkImageUsageFlags colorUsage;
    bool depthEnabled;
    VkExtent2D extent;
    VulkanTextureResource color;
    VulkanTextureResource depth;
};

#endif
