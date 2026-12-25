#include <cstdio>

#include "java/lang/Math.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/render/vulkan14/command/VulkanCommandPool.h"
#include "vsdk/toolkit/render/vulkan14/dynamicRendering/VulkanRenderingAttachments.h"
#include "vsdk/toolkit/render/vulkan14/image/VulkanImageReader.h"

uint32_t
VulkanImageReader::bytesPerPixel(VkFormat format)
{
    switch (format) {
    case VK_FORMAT_R32G32B32A32_SFLOAT:
        return 16;
    case VK_FORMAT_R8G8B8A8_UNORM:
    case VK_FORMAT_R8G8B8A8_SRGB:
    case VK_FORMAT_B8G8R8A8_UNORM:
    case VK_FORMAT_B8G8R8A8_SRGB:
        return 4;
    default:
        return 0;
    }
}

uint32_t
VulkanImageReader::findHostVisibleMemoryType(
    VkPhysicalDevice physicalDevice, uint32_t typeBits)
{
    const VkMemoryPropertyFlags wanted = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                         VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    VkPhysicalDeviceMemoryProperties memoryProperties;
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memoryProperties);
    for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; i++) {
        if ((typeBits & (1u << i)) != 0 &&
            (memoryProperties.memoryTypes[i].propertyFlags & wanted) == wanted) {
            return i;
        }
    }
    return ~0u;
}

void
VulkanImageReader::convertToRgb(const void *pixels, VkFormat format,
    const VkExtent2D &extent, float gamma, RGBImageUncompressed *outImage)
{
    const float inverseGamma = 1.0f / gamma;
    for (uint32_t y = 0; y < extent.height; y++) {
        for (uint32_t x = 0; x < extent.width; x++) {
            const size_t index = static_cast<size_t>(y) * extent.width + x;
            unsigned char r, g, b;
            if (format == VK_FORMAT_R32G32B32A32_SFLOAT) {
                const float *rgba = static_cast<const float *>(pixels) + index * 4;
                float channel[3];
                for (int c = 0; c < 3; c++) {
                    float v = rgba[c];
                    v = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
                    channel[c] = java::Math::pow(v, inverseGamma);
                }
                r = static_cast<unsigned char>(channel[0] * 255.0f);
                g = static_cast<unsigned char>(channel[1] * 255.0f);
                b = static_cast<unsigned char>(channel[2] * 255.0f);
            } else {
                const unsigned char *texel =
                    static_cast<const unsigned char *>(pixels) + index * 4;
                const bool bgra = format == VK_FORMAT_B8G8R8A8_UNORM ||
                                  format == VK_FORMAT_B8G8R8A8_SRGB;
                r = bgra ? texel[2] : texel[0];
                g = texel[1];
                b = bgra ? texel[0] : texel[2];
            }
            outImage->putPixel(static_cast<int>(x), static_cast<int>(y),
                static_cast<char>(r), static_cast<char>(g), static_cast<char>(b));
        }
    }
}

RGBImageUncompressed *
VulkanImageReader::readColor(VkDevice device, VkPhysicalDevice physicalDevice,
    VkQueue queue, uint32_t queueFamilyIndex, VkImage image, VkFormat format,
    const VkExtent2D &extent, VkImageLayout currentLayout, float gamma)
{
    const uint32_t pixelSize = bytesPerPixel(format);
    if (pixelSize == 0 || image == VK_NULL_HANDLE || extent.width == 0 ||
        extent.height == 0) {
        fprintf(stderr, "VulkanImageReader: unsupported image\n");
        return nullptr;
    }
    const VkDeviceSize byteCount = static_cast<VkDeviceSize>(extent.width) *
                                   extent.height * pixelSize;

    VkBufferCreateInfo bufferInfo{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bufferInfo.size = byteCount;
    bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VkBuffer staging = VK_NULL_HANDLE;
    if (vkCreateBuffer(device, &bufferInfo, nullptr, &staging) != VK_SUCCESS) {
        return nullptr;
    }
    VkMemoryRequirements requirements;
    vkGetBufferMemoryRequirements(device, staging, &requirements);
    VkMemoryAllocateInfo allocateInfo{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    allocateInfo.allocationSize = requirements.size;
    allocateInfo.memoryTypeIndex =
        findHostVisibleMemoryType(physicalDevice, requirements.memoryTypeBits);
    VkDeviceMemory memory = VK_NULL_HANDLE;
    if (allocateInfo.memoryTypeIndex == ~0u ||
        vkAllocateMemory(device, &allocateInfo, nullptr, &memory) != VK_SUCCESS ||
        vkBindBufferMemory(device, staging, memory, 0) != VK_SUCCESS) {
        if (memory != VK_NULL_HANDLE) {
            vkFreeMemory(device, memory, nullptr);
        }
        vkDestroyBuffer(device, staging, nullptr);
        return nullptr;
    }

    VulkanCommandPool commandPool(device, queueFamilyIndex,
        VK_COMMAND_POOL_CREATE_TRANSIENT_BIT, queue);
    VkCommandBuffer cmd = commandPool.createCommandBuffer();
    VulkanRenderingAttachments::cmdPipelineBarrier2(cmd,
        VulkanRenderingAttachments::makeImageBarrier2(image, currentLayout,
            VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            VK_ACCESS_2_SHADER_WRITE_BIT | VK_ACCESS_2_SHADER_READ_BIT |
                VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT,
            VK_IMAGE_ASPECT_COLOR_BIT));
    VkBufferImageCopy region{};
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1;
    region.imageExtent.width = extent.width;
    region.imageExtent.height = extent.height;
    region.imageExtent.depth = 1;
    vkCmdCopyImageToBuffer(cmd, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        staging, 1, &region);
    VulkanRenderingAttachments::cmdPipelineBarrier2(cmd,
        VulkanRenderingAttachments::makeImageBarrier2(image,
            VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, currentLayout,
            VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT,
            VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            VK_ACCESS_2_SHADER_WRITE_BIT | VK_ACCESS_2_SHADER_READ_BIT,
            VK_IMAGE_ASPECT_COLOR_BIT));
    commandPool.submitAndWait(cmd);

    RGBImageUncompressed *result = new RGBImageUncompressed();
    if (!result->init(static_cast<int>(extent.width),
            static_cast<int>(extent.height))) {
        delete result;
        result = nullptr;
    } else {
        void *mapped = nullptr;
        vkMapMemory(device, memory, 0, byteCount, 0, &mapped);
        convertToRgb(mapped, format, extent, gamma, result);
        vkUnmapMemory(device, memory);
    }
    vkFreeMemory(device, memory, nullptr);
    vkDestroyBuffer(device, staging, nullptr);
    return result;
}
