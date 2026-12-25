#ifndef __VULKAN_SWAP_CHAIN_FRAMES__
#define __VULKAN_SWAP_CHAIN_FRAMES__

#include <cstdint>
#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/swapChain/VulkanSwapChain.h"

/**
Frame loop over a presentation surface: the swap chain, one command buffer
and one fence per swap chain image, and a depth buffer of the same size.

Typical frame:
    VkCommandBuffer cmd = frames.beginFrame();
    ... record offscreen work ...
    frames.cmdBeginRendering(cmd, clearColor);
    ... draw into the presentation image ...
    frames.cmdEndRendering(cmd);
    frames.endFrame();

The surface comes from the windowing layer (GLFW, Xlib, ...); this class
does not know it.
*/
class VulkanSwapChainFrames {
  public:
    VulkanSwapChainFrames();
    ~VulkanSwapChainFrames();

    /**
    @param depthFormat VK_FORMAT_UNDEFINED picks the first supported depth
    stencil format
    */
    bool init(VkDevice device, VkPhysicalDevice physicalDevice, VkQueue queue,
        uint32_t queueFamilyIndex, VkSurfaceKHR surface, uint32_t width,
        uint32_t height, VkFormat colorFormat = VK_FORMAT_B8G8R8A8_UNORM,
        VkFormat depthFormat = VK_FORMAT_UNDEFINED, bool vsync = false);
    void deinit();

    /** Recreates the swap chain images and the depth buffer */
    VkExtent2D resize(uint32_t width, uint32_t height);

    /**
    Acquires the next image, waits until its command buffer is free and
    begins recording it.
    */
    VkCommandBuffer beginFrame();
    /** Ends the command buffer, submits it and presents the image */
    void endFrame();

    /**
    Transitions the active image to a color attachment and begins dynamic
    rendering on it (and on the depth buffer), clearing both.
    */
    void cmdBeginRendering(VkCommandBuffer cmd, const VkClearColorValue &clearColor);
    /** Ends dynamic rendering and transitions the image for presentation */
    void cmdEndRendering(VkCommandBuffer cmd);

    VkExtent2D getExtent() const;
    VkFormat getColorFormat() const;
    VkFormat getDepthFormat() const;
    uint32_t getImageCount() const;
    uint32_t getActiveImageIndex() const;
    VkImage getActiveImage();
    VkImageView getActiveImageView();
    VkImageView getDepthImageView() const;
    VkCommandPool getCommandPool() const;

  private:
    void createDepthBuffer();
    void destroyDepthBuffer();
    void submitAndWaitTemporary(VkCommandBuffer cmd);
    VkCommandBuffer beginTemporary();
    uint32_t findMemoryType(uint32_t typeBits, VkMemoryPropertyFlags properties) const;

    VkDevice vkDevice;
    VkPhysicalDevice vkPhysicalDevice;
    VkQueue vkQueue;
    uint32_t queueFamilyIndex;
    VkCommandPool commandPool;
    VulkanSwapChain swapChain;
    java::ArrayList<VkCommandBuffer> commandBuffers;
    java::ArrayList<VkFence> fences;
    VkImage depthImage;
    VkDeviceMemory depthMemory;
    VkImageView depthImageView;
    VkExtent2D extent;
    VkFormat colorFormat;
    VkFormat depthFormat;
    bool vsync;
};

#endif
