
#include "vsdk/toolkit/render/vulkan14/swapChain/VulkanSwapChain.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/vulkan14/debug/VulkanError.h"
#include <cstdio>

#include "vsdk/toolkit/render/vulkan14/debug/VulkanDebugUtil.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
bool
VulkanSwapChain::init(VkDevice device, VkPhysicalDevice physicalDevice, VkQueue queue,
    uint32_t queueFamilyIndex, VkSurfaceKHR surface, VkFormat format,
    VkImageUsageFlags imageUsage)
{
    if (!(!vkDevice)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    vkDevice = device;
    vkPhysicalDevice = physicalDevice;
    vkSwapchainKHR = VK_NULL_HANDLE;
    vkQueue = queue;
    uint32TQueueFamilyIndex = queueFamilyIndex;
    uint32TCurrentSemaphore = 0;
    vkSurfaceKHR = surface;
    vkImageUsageFlags = imageUsage;

    VkResult result;

    uint32_t formatCount;
    result = vkGetPhysicalDeviceSurfaceFormatsKHR(
        vkPhysicalDevice, vkSurfaceKHR, &formatCount, nullptr);
    if (!(!result)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    java::ArrayList<VkSurfaceFormatKHR> surfFormats(formatCount);
    for (uint32_t i = 0; i < formatCount; i++) {
        surfFormats.add(VkSurfaceFormatKHR{});
    }
    result = vkGetPhysicalDeviceSurfaceFormatsKHR(
        vkPhysicalDevice, vkSurfaceKHR, &formatCount, ArrayListStorage::data(surfFormats));
    if (!(!result)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    this->format = VK_FORMAT_B8G8R8A8_UNORM;
    vkColorSpaceKHRSurface = surfFormats.get(0).colorSpace;

    for (uint32_t i = 0; i < formatCount; i++) {
        if (surfFormats.get(i).format == format) {
            this->format = format;
            vkColorSpaceKHRSurface = surfFormats.get(i).colorSpace;
            return true;
        }
    }

    return false;
}

VkExtent2D
VulkanSwapChain::update(int width, int height, bool vsync)
{
    VkResult err;
    VkSwapchainKHR oldSwapchain = vkSwapchainKHR;

    VULKAN14_CHECK(waitIdle());

    VkSurfaceCapabilitiesKHR surfCapabilities;
    VULKAN14_CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
        vkPhysicalDevice, vkSurfaceKHR, &surfCapabilities));

    uint32_t presentModeCount;
    VULKAN14_CHECK(vkGetPhysicalDeviceSurfacePresentModesKHR(
        vkPhysicalDevice, vkSurfaceKHR, &presentModeCount, nullptr));
    java::ArrayList<VkPresentModeKHR> presentModes(presentModeCount);
    for (uint32_t i = 0; i < presentModeCount; i++) {
        presentModes.add(VkPresentModeKHR{});
    }
    VULKAN14_CHECK(vkGetPhysicalDeviceSurfacePresentModesKHR(
        vkPhysicalDevice, vkSurfaceKHR, &presentModeCount, ArrayListStorage::data(presentModes)));

    VkExtent2D swapchainExtent;

    if (surfCapabilities.currentExtent.width == (uint32_t)-1) {

        swapchainExtent.width = width;
        swapchainExtent.height = height;
    } else {

        swapchainExtent = surfCapabilities.currentExtent;
    }

    if (!(swapchainExtent.width && swapchainExtent.height)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    VkPresentModeKHR swapchainPresentMode = VK_PRESENT_MODE_FIFO_KHR;
    constexpr VkPresentModeKHR preferredVsyncOffMode =
        VK_PRESENT_MODE_MAILBOX_KHR;

    if (!vsync) {
        for (uint32_t i = 0; i < presentModeCount; i++) {
            if (presentModes.get(i) == VK_PRESENT_MODE_MAILBOX_KHR) {
                swapchainPresentMode = VK_PRESENT_MODE_MAILBOX_KHR;
            }
            if (presentModes.get(i) == VK_PRESENT_MODE_IMMEDIATE_KHR) {
                swapchainPresentMode = VK_PRESENT_MODE_IMMEDIATE_KHR;
            }
            if (swapchainPresentMode == preferredVsyncOffMode) {
                break;
            }
        }
    }

    uint32_t desiredNumberOfSwapchainImages =
        surfCapabilities.minImageCount + 1;
    if ((surfCapabilities.maxImageCount > 0) &&
        (desiredNumberOfSwapchainImages > surfCapabilities.maxImageCount)) {

        desiredNumberOfSwapchainImages = surfCapabilities.maxImageCount;
    }

    VkSurfaceTransformFlagBitsKHR preTransform;
    if (surfCapabilities.supportedTransforms &
        VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR) {
        preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
    } else {
        preTransform = surfCapabilities.currentTransform;
    }

    VkSwapchainCreateInfoKHR swapchain = {
        VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    swapchain.surface = vkSurfaceKHR;
    swapchain.minImageCount = desiredNumberOfSwapchainImages;
    swapchain.imageFormat = format;
    swapchain.imageColorSpace = vkColorSpaceKHRSurface;
    swapchain.imageExtent = swapchainExtent;
    swapchain.imageUsage = vkImageUsageFlags;
    swapchain.preTransform = preTransform;
    swapchain.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    swapchain.imageArrayLayers = 1;
    swapchain.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    swapchain.queueFamilyIndexCount = 1;
    swapchain.pQueueFamilyIndices = &uint32TQueueFamilyIndex;
    swapchain.presentMode = swapchainPresentMode;
    swapchain.oldSwapchain = oldSwapchain;
    swapchain.clipped = true;

    err = vkCreateSwapchainKHR(vkDevice, &swapchain, nullptr, &vkSwapchainKHR);
    if (!(!err)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    VulkanDebugUtil debugUtil(vkDevice);

    debugUtil.setObjectName(vkSwapchainKHR, "SwapChain::vkSwapchainKHR");

    if (oldSwapchain != VK_NULL_HANDLE) {
        for (long int i = 0; i < vectorSwapChainEntry.size(); i++) {
            vkDestroyImageView(vkDevice, vectorSwapChainEntry.get(i).imageView, nullptr);
        }

        for (long int i = 0; i < vectorSwapChainSemaphoreEntry.size(); i++) {
            vkDestroySemaphore(vkDevice, vectorSwapChainSemaphoreEntry.get(i).readSemaphore, nullptr);
            vkDestroySemaphore(vkDevice, vectorSwapChainSemaphoreEntry.get(i).writtenSemaphore, nullptr);
        }

        vkDestroySwapchainKHR(vkDevice, oldSwapchain, nullptr);
    }

    err =
        vkGetSwapchainImagesKHR(vkDevice, vkSwapchainKHR, &imageCount, nullptr);
    if (!(!err)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    vectorSwapChainEntry.clear();
    for (uint32_t i = 0; i < imageCount; i++) {
        vectorSwapChainEntry.add(VulkanSwapChainEntry{});
    }

    java::ArrayList<VkImage> images(imageCount);
    for (uint32_t i = 0; i < imageCount; i++) {
        images.add(VkImage{VK_NULL_HANDLE});
    }

    err = vkGetSwapchainImagesKHR(
        vkDevice, vkSwapchainKHR, &imageCount, ArrayListStorage::data(images));
    if (!(!err)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    for (uint32_t i = 0; i < imageCount; i++) {
        VulkanSwapChainEntry &entry = vectorSwapChainEntry.get(i);

        entry.image = images.get(i);

        VkImageViewCreateInfo viewCreateInfo = {
            VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, nullptr, 0, entry.image,
            VK_IMAGE_VIEW_TYPE_2D, format,
            {VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_G,
                VK_COMPONENT_SWIZZLE_B, VK_COMPONENT_SWIZZLE_A},
            {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};

        err = vkCreateImageView(
            vkDevice, &viewCreateInfo, nullptr, &entry.imageView);
        if (!(!err)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }

        debugUtil.setObjectName(entry.image,
            java::String("swapchainImage:") +
                java::String::valueOf(static_cast<unsigned int>(i)));
        debugUtil.setObjectName(
            entry.imageView,
            java::String("swapchainImageView:") +
                java::String::valueOf(static_cast<unsigned int>(i)));
    }

    vectorSwapChainSemaphoreEntry.clear();
    for (uint32_t i = 0; i < getSemaphoreCycleCount(); i++) {
        vectorSwapChainSemaphoreEntry.add(VulkanSwapChainSemaphoreEntry{});
    }

    for (uint32_t i = 0; i < getSemaphoreCycleCount(); i++) {
        VulkanSwapChainSemaphoreEntry &entry = vectorSwapChainSemaphoreEntry.get(i);

        VkSemaphoreCreateInfo semCreateInfo = {
            VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};

        err = vkCreateSemaphore(
            vkDevice, &semCreateInfo, nullptr, &entry.readSemaphore);
        if (!(!err)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }
        err = vkCreateSemaphore(
            vkDevice, &semCreateInfo, nullptr, &entry.writtenSemaphore);
        if (!(!err)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }

        debugUtil.setObjectName(
            entry.readSemaphore,
            java::String("swapchainReadSemaphore:") +
                java::String::valueOf(static_cast<unsigned int>(i)));
        debugUtil.setObjectName(entry.writtenSemaphore,
            java::String("swapchainWrittenSemaphore:") +
                java::String::valueOf(static_cast<unsigned int>(i)));
    }

    boolVsync = vsync;
    vkExtent2D = swapchainExtent;

    uint32TCurrentSemaphore = 0;
    activeImageIndex = 0;

    return swapchainExtent;
}

void
VulkanSwapChain::deinitResources()
{
    if (!vkDevice) {
        return;
    }

    VULKAN14_CHECK(waitIdle());

    for (long int i = 0; i < vectorSwapChainEntry.size(); i++) {
        vkDestroyImageView(vkDevice, vectorSwapChainEntry.get(i).imageView, nullptr);
    }

    for (long int i = 0; i < vectorSwapChainSemaphoreEntry.size(); i++) {
        vkDestroySemaphore(vkDevice, vectorSwapChainSemaphoreEntry.get(i).readSemaphore, nullptr);
        vkDestroySemaphore(vkDevice, vectorSwapChainSemaphoreEntry.get(i).writtenSemaphore, nullptr);
    }

    if (vkSwapchainKHR) {
        vkDestroySwapchainKHR(vkDevice, vkSwapchainKHR, nullptr);
        vkSwapchainKHR = VK_NULL_HANDLE;
    }

    vectorSwapChainEntry.clear();
}

void
VulkanSwapChain::deinit()
{
    deinitResources();

    vkPhysicalDevice = VK_NULL_HANDLE;
    vkDevice = VK_NULL_HANDLE;
    vkSurfaceKHR = VK_NULL_HANDLE;
}

bool
VulkanSwapChain::acquire()
{
    const int width = static_cast<int>(vkExtent2D.width);
    const int height = static_cast<int>(vkExtent2D.height);

    for (int i = 0; i < 2; i++) {
        VkResult result = vkAcquireNextImageKHR(vkDevice, vkSwapchainKHR,
            UINT64_MAX, getActiveReadSemaphore(), (VkFence)VK_NULL_HANDLE,
            &activeImageIndex);

        if (result == VK_SUCCESS) {
            return true;
        }
        if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
            deinitResources();
            update(width, height, boolVsync);
        } else {
            return false;
        }
    }

    return false;
}

VkSemaphore
VulkanSwapChain::getActiveWrittenSemaphore()
{
    return vectorSwapChainSemaphoreEntry.get((uint32TCurrentSemaphore % getSemaphoreCycleCount()))
        .writtenSemaphore;
}

VkSemaphore
VulkanSwapChain::getActiveReadSemaphore()
{
    return vectorSwapChainSemaphoreEntry.get((uint32TCurrentSemaphore % getSemaphoreCycleCount()))
        .readSemaphore;
}

void
VulkanSwapChain::present(VkQueue queue)
{
    VkPresentInfoKHR presentInfo{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    VkSemaphore &written =
        vectorSwapChainSemaphoreEntry.get((uint32TCurrentSemaphore % getSemaphoreCycleCount()))
            .writtenSemaphore;
    presentInfo.swapchainCount = 1;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = &written;
    presentInfo.pSwapchains = &vkSwapchainKHR;
    presentInfo.pImageIndices = &activeImageIndex;
    uint32TCurrentSemaphore++;

    vkQueuePresentKHR(queue, &presentInfo);
}

VkImageView
VulkanSwapChain::getImageView(uint32_t i)
{
    if (i >= imageCount) {
        return nullptr;
    }
    return vectorSwapChainEntry.get(i).imageView;
}

VkImage
VulkanSwapChain::getImage(uint32_t i)
{
    if (i >= imageCount) {
        return VK_NULL_HANDLE;
    }
    return vectorSwapChainEntry.get(i).image;
}
