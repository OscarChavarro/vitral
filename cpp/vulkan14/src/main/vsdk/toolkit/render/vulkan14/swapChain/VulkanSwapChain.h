#ifndef __VULKAN_SWAP_CHAIN__
#define __VULKAN_SWAP_CHAIN__


#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>
#include "vsdk/toolkit/render/vulkan14/swapChain/VulkanSwapChainEntry.h"
#include "vsdk/toolkit/render/vulkan14/swapChain/VulkanSwapChainSemaphoreEntry.h"

class VulkanSwapChain {
  private:


    VkDevice vkDevice = VK_NULL_HANDLE;
    VkPhysicalDevice vkPhysicalDevice = VK_NULL_HANDLE;

    VkQueue vkQueue{};
    uint32_t uint32TQueueFamilyIndex{0};

    VkSurfaceKHR vkSurfaceKHR{};
    VkFormat format{};
    VkColorSpaceKHR vkColorSpaceKHRSurface{};

    uint32_t imageCount{0};
    VkSwapchainKHR vkSwapchainKHR{};

    java::ArrayList<VulkanSwapChainEntry> vectorSwapChainEntry;
    java::ArrayList<VulkanSwapChainSemaphoreEntry> vectorSwapChainSemaphoreEntry;

    uint32_t activeImageIndex{0};

    uint32_t uint32TCurrentSemaphore{0};

    VkExtent2D vkExtent2D{0, 0};

    bool boolVsync = false;

    VkImageUsageFlags vkImageUsageFlags{};

    VkResult
    waitIdle()
    {
        return vkDeviceWaitIdle(vkDevice);
    }

    void deinitResources();

  public:
    VulkanSwapChain(VulkanSwapChain const &) = delete;
    VulkanSwapChain &operator=(VulkanSwapChain const &) = delete;

    VulkanSwapChain() {}

    static constexpr VkFormat DEFAULT_IMAGE_FORMAT = VK_FORMAT_B8G8R8A8_UNORM;

    static constexpr VkImageUsageFlags DEFAULT_IMAGE_USAGE =
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_STORAGE_BIT |
        VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;

    VulkanSwapChain(VkDevice device, VkPhysicalDevice physicalDevice, VkQueue queue,
        uint32_t queueFamilyIndex, VkSurfaceKHR surface,
        VkFormat format = DEFAULT_IMAGE_FORMAT,
        VkImageUsageFlags imageUsage = DEFAULT_IMAGE_USAGE)
    {
        init(device, physicalDevice, queue, queueFamilyIndex, surface, format,
            imageUsage);
    }
    ~VulkanSwapChain() { deinit(); }

    bool init(VkDevice device, VkPhysicalDevice physicalDevice, VkQueue queue,
        uint32_t queueFamilyIndex, VkSurfaceKHR surface,
        VkFormat format = DEFAULT_IMAGE_FORMAT,
        VkImageUsageFlags imageUsage = DEFAULT_IMAGE_USAGE);

    void deinit();

    VkExtent2D update(int width, int height, bool vsync);
    bool acquire();

    uint32_t
    getSemaphoreCycleCount() const
    {
        return imageCount + 1;
    }

  public:
    void present(VkQueue queue);

    VkSemaphore getActiveReadSemaphore();
    VkSemaphore getActiveWrittenSemaphore();
    uint32_t
    getActiveImageIndex() const
    {
        return activeImageIndex;
    }

    uint32_t
    getImageCount() const
    {
        return imageCount;
    }
    VkImage getImage(uint32_t i);
    VkImageView getImageView(uint32_t i);
    VkFormat
    getFormat() const
    {
        return format;
    }
};

#endif
