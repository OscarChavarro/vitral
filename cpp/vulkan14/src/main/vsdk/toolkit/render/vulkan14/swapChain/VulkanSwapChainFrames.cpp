#include <cstdio>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/vulkan14/dynamicRendering/VulkanRenderingAttachments.h"
#include "vsdk/toolkit/render/vulkan14/swapChain/VulkanSwapChainFrames.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

VulkanSwapChainFrames::VulkanSwapChainFrames()
    : vkDevice(VK_NULL_HANDLE), vkPhysicalDevice(VK_NULL_HANDLE),
      vkQueue(VK_NULL_HANDLE), queueFamilyIndex(VK_QUEUE_FAMILY_IGNORED),
      commandPool(VK_NULL_HANDLE), depthImage(VK_NULL_HANDLE),
      depthMemory(VK_NULL_HANDLE), depthImageView(VK_NULL_HANDLE),
      colorFormat(VK_FORMAT_B8G8R8A8_UNORM), depthFormat(VK_FORMAT_UNDEFINED),
      vsync(false)
{
    extent.width = 0;
    extent.height = 0;
}

VulkanSwapChainFrames::~VulkanSwapChainFrames()
{
    deinit();
}

bool
VulkanSwapChainFrames::init(VkDevice device, VkPhysicalDevice physicalDevice,
    VkQueue queue, uint32_t inQueueFamilyIndex, VkSurfaceKHR surface,
    uint32_t width, uint32_t height, VkFormat inColorFormat,
    VkFormat inDepthFormat, bool inVsync)
{
    vkDevice = device;
    vkPhysicalDevice = physicalDevice;
    vkQueue = queue;
    queueFamilyIndex = inQueueFamilyIndex;
    colorFormat = inColorFormat;
    depthFormat = inDepthFormat;
    vsync = inVsync;

    VkCommandPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = queueFamilyIndex;
    if (vkCreateCommandPool(device, &poolInfo, nullptr, &commandPool) !=
        VK_SUCCESS) {
        return false;
    }

    if (depthFormat == VK_FORMAT_UNDEFINED) {
        static const VkFormat candidates[] = {VK_FORMAT_D24_UNORM_S8_UINT,
            VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D16_UNORM_S8_UINT};
        for (int i = 0; i < 3; i++) {
            VkFormatProperties properties;
            vkGetPhysicalDeviceFormatProperties(
                physicalDevice, candidates[i], &properties);
            if ((properties.optimalTilingFeatures &
                    VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0) {
                depthFormat = candidates[i];
                break;
            }
        }
    }

    if (!swapChain.init(device, physicalDevice, queue, queueFamilyIndex,
            surface, colorFormat)) {
        return false;
    }
    extent = swapChain.update(static_cast<int>(width), static_cast<int>(height), vsync);
    colorFormat = swapChain.getFormat();

    fences.clear();
    commandBuffers.clear();
    for (uint32_t i = 0; i < swapChain.getImageCount(); i++) {
        VkFenceCreateInfo fenceInfo{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        VkFence fence = VK_NULL_HANDLE;
        vkCreateFence(device, &fenceInfo, nullptr, &fence);
        fences.add(fence);
        commandBuffers.add(VK_NULL_HANDLE);
    }
    VkCommandBufferAllocateInfo allocateInfo{
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    allocateInfo.commandPool = commandPool;
    allocateInfo.commandBufferCount = swapChain.getImageCount();
    allocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    vkAllocateCommandBuffers(device, &allocateInfo, ArrayListStorage::data(commandBuffers));

    createDepthBuffer();
    return true;
}

void
VulkanSwapChainFrames::deinit()
{
    if (vkDevice == VK_NULL_HANDLE) {
        return;
    }
    vkDeviceWaitIdle(vkDevice);
    destroyDepthBuffer();
    for (long int i = 0; i < fences.size(); i++) {
        vkDestroyFence(vkDevice, fences.get(i), nullptr);
        vkFreeCommandBuffers(vkDevice, commandPool, 1, &commandBuffers.get(i));
    }
    fences.clear();
    commandBuffers.clear();
    swapChain.deinit();
    vkDestroyCommandPool(vkDevice, commandPool, nullptr);
    commandPool = VK_NULL_HANDLE;
    vkDevice = VK_NULL_HANDLE;
}

VkExtent2D
VulkanSwapChainFrames::resize(uint32_t width, uint32_t height)
{
    if (width == 0 || height == 0) {
        return extent;
    }
    vkDeviceWaitIdle(vkDevice);
    vkQueueWaitIdle(vkQueue);
    extent = swapChain.update(static_cast<int>(width), static_cast<int>(height), vsync);
    createDepthBuffer();
    return extent;
}

VkCommandBuffer
VulkanSwapChainFrames::beginFrame()
{
    if (!swapChain.acquire()) {
        fprintf(stderr, "VulkanSwapChainFrames: cannot acquire an image\n");
    }
    const uint32_t imageIndex = swapChain.getActiveImageIndex();
    VkResult result = VK_SUCCESS;
    do {
        result = vkWaitForFences(
            vkDevice, 1, &fences.get(imageIndex), VK_TRUE, 1000000);
    } while (result == VK_TIMEOUT);
    if (result != VK_SUCCESS) {
        fprintf(stderr, "VulkanSwapChainFrames: fence wait failed\n");
    }

    VkCommandBuffer cmd = commandBuffers.get(imageIndex);
    VkCommandBufferBeginInfo beginInfo{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmd, &beginInfo);
    return cmd;
}

void
VulkanSwapChainFrames::endFrame()
{
    const uint32_t imageIndex = swapChain.getActiveImageIndex();
    vkEndCommandBuffer(commandBuffers.get(imageIndex));
    vkResetFences(vkDevice, 1, &fences.get(imageIndex));

    VkSemaphore semaphoreRead = swapChain.getActiveReadSemaphore();
    VkSemaphore semaphoreWrite = swapChain.getActiveWrittenSemaphore();
    const VkPipelineStageFlags waitStageMask =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submitInfo{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submitInfo.pWaitDstStageMask = &waitStageMask;
    submitInfo.pWaitSemaphores = &semaphoreRead;
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = &semaphoreWrite;
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pCommandBuffers = &commandBuffers.get(imageIndex);
    submitInfo.commandBufferCount = 1;
    vkQueueSubmit(vkQueue, 1, &submitInfo, fences.get(imageIndex));
    swapChain.present(vkQueue);
}

void
VulkanSwapChainFrames::cmdBeginRendering(
    VkCommandBuffer cmd, const VkClearColorValue &clearColor)
{
    // Swap chain images are used only after vkAcquireNextImageKHR, so the
    // first transition happens here, from UNDEFINED: the color attachment
    // is cleared, its previous contents are not needed.
    VulkanRenderingAttachments::cmdTransitionForPresentationRendering(
        cmd, getActiveImage(), VK_IMAGE_LAYOUT_UNDEFINED);

    VkClearValue colorClear;
    colorClear.color = clearColor;
    VkClearValue depthClear;
    depthClear.depthStencil.depth = 1.0f;
    depthClear.depthStencil.stencil = 0;
    const VkRenderingAttachmentInfo colorAttachment =
        VulkanRenderingAttachments::makeColorAttachmentInfo(getActiveImageView(),
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, colorClear,
            VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE);
    const VkRenderingAttachmentInfo depthAttachment =
        VulkanRenderingAttachments::makeDepthAttachmentInfo(depthImageView,
            VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, depthClear,
            VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE);
    VkRect2D renderArea;
    renderArea.offset.x = 0;
    renderArea.offset.y = 0;
    renderArea.extent = extent;
    const VkRenderingInfo renderingInfo =
        VulkanRenderingAttachments::makeRenderingInfo(
            renderArea, colorAttachment, &depthAttachment);
    vkCmdBeginRendering(cmd, &renderingInfo);
}

void
VulkanSwapChainFrames::cmdEndRendering(VkCommandBuffer cmd)
{
    vkCmdEndRendering(cmd);
    VulkanRenderingAttachments::cmdTransitionForPresent(cmd, getActiveImage());
}

void
VulkanSwapChainFrames::createDepthBuffer()
{
    destroyDepthBuffer();

    const VkImageAspectFlags aspect =
        VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
    VkImageCreateInfo imageInfo{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.extent.width = extent.width;
    imageInfo.extent.height = extent.height;
    imageInfo.extent.depth = 1;
    imageInfo.format = depthFormat;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT |
                      VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    vkCreateImage(vkDevice, &imageInfo, nullptr, &depthImage);

    VkMemoryRequirements requirements;
    vkGetImageMemoryRequirements(vkDevice, depthImage, &requirements);
    VkMemoryAllocateInfo allocateInfo{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    allocateInfo.allocationSize = requirements.size;
    allocateInfo.memoryTypeIndex = findMemoryType(
        requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    vkAllocateMemory(vkDevice, &allocateInfo, nullptr, &depthMemory);
    vkBindImageMemory(vkDevice, depthImage, depthMemory, 0);

    VkImageSubresourceRange range{};
    range.aspectMask = aspect;
    range.levelCount = 1;
    range.layerCount = 1;

    VkCommandBuffer cmd = beginTemporary();
    VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    barrier.newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    barrier.image = depthImage;
    barrier.subresourceRange = range;
    barrier.srcAccessMask = 0;
    barrier.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT, 0, 0, nullptr, 0, nullptr,
        1, &barrier);
    submitAndWaitTemporary(cmd);

    VkImageViewCreateInfo viewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = depthFormat;
    viewInfo.subresourceRange = range;
    viewInfo.image = depthImage;
    vkCreateImageView(vkDevice, &viewInfo, nullptr, &depthImageView);
}

void
VulkanSwapChainFrames::destroyDepthBuffer()
{
    if (depthImageView != VK_NULL_HANDLE) {
        vkDestroyImageView(vkDevice, depthImageView, nullptr);
        depthImageView = VK_NULL_HANDLE;
    }
    if (depthImage != VK_NULL_HANDLE) {
        vkDestroyImage(vkDevice, depthImage, nullptr);
        depthImage = VK_NULL_HANDLE;
    }
    if (depthMemory != VK_NULL_HANDLE) {
        vkFreeMemory(vkDevice, depthMemory, nullptr);
        depthMemory = VK_NULL_HANDLE;
    }
}

VkCommandBuffer
VulkanSwapChainFrames::beginTemporary()
{
    VkCommandBufferAllocateInfo allocateInfo{
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    allocateInfo.commandBufferCount = 1;
    allocateInfo.commandPool = commandPool;
    allocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    vkAllocateCommandBuffers(vkDevice, &allocateInfo, &cmd);
    VkCommandBufferBeginInfo beginInfo{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmd, &beginInfo);
    return cmd;
}

void
VulkanSwapChainFrames::submitAndWaitTemporary(VkCommandBuffer cmd)
{
    vkEndCommandBuffer(cmd);
    VkSubmitInfo submitInfo{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &cmd;
    vkQueueSubmit(vkQueue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(vkQueue);
    vkFreeCommandBuffers(vkDevice, commandPool, 1, &cmd);
}

uint32_t
VulkanSwapChainFrames::findMemoryType(
    uint32_t typeBits, VkMemoryPropertyFlags properties) const
{
    VkPhysicalDeviceMemoryProperties memoryProperties;
    vkGetPhysicalDeviceMemoryProperties(vkPhysicalDevice, &memoryProperties);
    for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; i++) {
        if ((typeBits & (1u << i)) != 0 &&
            (memoryProperties.memoryTypes[i].propertyFlags & properties) ==
                properties) {
            return i;
        }
    }
    fprintf(stderr, "VulkanSwapChainFrames: no suitable memory type\n");
    return ~0u;
}

VkExtent2D
VulkanSwapChainFrames::getExtent() const
{
    return extent;
}

VkFormat
VulkanSwapChainFrames::getColorFormat() const
{
    return colorFormat;
}

VkFormat
VulkanSwapChainFrames::getDepthFormat() const
{
    return depthFormat;
}

uint32_t
VulkanSwapChainFrames::getImageCount() const
{
    return swapChain.getImageCount();
}

uint32_t
VulkanSwapChainFrames::getActiveImageIndex() const
{
    return swapChain.getActiveImageIndex();
}

VkImage
VulkanSwapChainFrames::getActiveImage()
{
    return swapChain.getImage(swapChain.getActiveImageIndex());
}

VkImageView
VulkanSwapChainFrames::getActiveImageView()
{
    return swapChain.getImageView(swapChain.getActiveImageIndex());
}

VkImageView
VulkanSwapChainFrames::getDepthImageView() const
{
    return depthImageView;
}

VkCommandPool
VulkanSwapChainFrames::getCommandPool() const
{
    return commandPool;
}
