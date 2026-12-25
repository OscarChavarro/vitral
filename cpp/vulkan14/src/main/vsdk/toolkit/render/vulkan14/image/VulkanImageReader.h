#ifndef __VULKAN_IMAGE_READER__
#define __VULKAN_IMAGE_READER__

#include <cstdint>
#include <vulkan/vulkan_core.h>

class RGBImageUncompressed;

/**
Copies a color image from the device to a vitral `RGBImageUncompressed`
(the Vulkan counterpart of `OpenGL4FrameBufferReader::readColor`).

Supported formats: VK_FORMAT_R32G32B32A32_SFLOAT (linear radiance, clamped
to [0, 1] and encoded with `1 / gamma`), and the 8 bit UNORM / SRGB RGBA or
BGRA formats (copied as they are). The image must have been created with
VK_IMAGE_USAGE_TRANSFER_SRC_BIT and is returned to `currentLayout`.
*/
class VulkanImageReader {
  public:
    /** @return a new image owned by the caller, or null on failure */
    static RGBImageUncompressed *readColor(VkDevice device,
        VkPhysicalDevice physicalDevice, VkQueue queue,
        uint32_t queueFamilyIndex, VkImage image, VkFormat format,
        const VkExtent2D &extent,
        VkImageLayout currentLayout = VK_IMAGE_LAYOUT_GENERAL,
        float gamma = 2.2f);

  private:
    static uint32_t bytesPerPixel(VkFormat format);
    static uint32_t findHostVisibleMemoryType(
        VkPhysicalDevice physicalDevice, uint32_t typeBits);
    static void convertToRgb(const void *pixels, VkFormat format,
        const VkExtent2D &extent, float gamma, RGBImageUncompressed *outImage);
};

#endif
