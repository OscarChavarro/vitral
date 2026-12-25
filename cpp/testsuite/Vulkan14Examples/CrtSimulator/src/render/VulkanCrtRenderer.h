#ifndef __VULKAN_CRT_RENDERER__
#define __VULKAN_CRT_RENDERER__

#include <cstdint>

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "render/VulkanBeamDepositPass.h"
#include "render/VulkanDisplayFileBuffers.h"
#include "render/VulkanPhosphorDecayPass.h"
#include "vsdk/toolkit/render/vulkan14/image/VulkanOffscreenRenderTarget.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocatorDma.h"
#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanFullscreenPass.h"
#include "vsdk/toolkit/render/vulkan14/shader/VulkanSpirvReader.h"
#include "vsdk/toolkit/render/vulkan14/swapChain/VulkanSwapChainFrames.h"

class CrtFrame;

/**
Frame orchestration of the CRT simulator. The tube face is two rgba16f
images the size of the window (`phosphor.glsl`): the stored phosphor state
and what the eye sees. Every frame:

1. `VulkanPhosphorDecayPass` (compute): ages the phosphor, applies erases.
2. `VulkanBeamDepositPass` (raster, additive): the strokes the beam traced
   during the frame (`CrtFrame::draws`), from the display file buffers.
3. `VulkanFullscreenPass` with `crtCompose.frag`: the frame image through
   the tube optics, into the swap chain image.

The images keep their contents from frame to frame (they are the
phosphor), so the barriers at the start of a frame wait for the previous
one. Resizing recreates them, which erases the tube.
*/
class VulkanCrtRenderer {
  public:
    VulkanCrtRenderer();

    void init(VkDevice device, VkPhysicalDevice physicalDevice, VkQueue queue,
        uint32_t queueFamilyIndex, const java::ArrayList<java::String> &searchPaths);
    bool attachSurface(VkSurfaceKHR surface, uint32_t width, uint32_t height,
        bool vsync);
    void resize(uint32_t width, uint32_t height);
    /** True once after the tube images were recreated (they are erased) */
    bool takeResizedFlag();
    void drawFrame(const CrtFrame &frame);
    void destroy();

    VkExtent2D getExtent() const;

  private:
    void createPhosphorImages(const VkExtent2D &extent);
    void cmdPhosphorBarrier(VkCommandBuffer cmd, VkPipelineStageFlags2 srcStage,
        VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage,
        VkAccessFlags2 dstAccess) const;

    VkDevice vkDevice;
    VkPhysicalDevice vkPhysicalDevice;
    VkQueue vkQueue;
    uint32_t queueFamilyIndex;

    VulkanResourceAllocatorDma resourceAllocator;
    VulkanSpirvReader spirvReader;
    VulkanSwapChainFrames frames;
    VulkanOffscreenRenderTarget storedImage;
    VulkanOffscreenRenderTarget frameImage;
    VulkanPhosphorDecayPass decayPass;
    VulkanBeamDepositPass depositPass;
    VulkanFullscreenPass composePass;
    VulkanDisplayFileBuffers displayFileBuffers;
    bool surfaceAttached;
    bool imagesErasePending;
    bool resized;
    uint64_t frameNumber;
};

#endif
