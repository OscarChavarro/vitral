#ifndef __VULKAN_CRT_RENDERER__
#define __VULKAN_CRT_RENDERER__

#include <cstdint>
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/media/crt/CrtComposeParameters.h"
#include "vsdk/toolkit/render/vulkan14/command/VulkanCommandPool.h"
#include "vsdk/toolkit/render/vulkan14/crt/VulkanBeamDepositPass.h"
#include "vsdk/toolkit/render/vulkan14/crt/VulkanBeamDisplayFileBuffers.h"
#include "vsdk/toolkit/render/vulkan14/crt/VulkanPhosphorDecayPass.h"
#include "vsdk/toolkit/render/vulkan14/image/VulkanOffscreenRenderTarget.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocatorDma.h"
#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanFullscreenPass.h"
#include "vsdk/toolkit/render/vulkan14/shader/VulkanSpirvReader.h"
#include "vsdk/toolkit/render/vulkan14/swapChain/VulkanSwapChainFrames.h"

class CrtFrame;
class RGBImageUncompressed;

/**
Shows the frames of a `CrtDisplay`. The tube face is two rgba16f images
(`crt/phosphor.glsl`), of the size of the window or of the square in its
center: the stored phosphor state and what the eye sees. Every frame:

1. `VulkanPhosphorDecayPass` (compute): ages the phosphor, applies erases.
2. `VulkanBeamDepositPass` (raster, additive): the strokes the beam traced
   during the frame (`CrtFrame::getDraws`), from the display file buffers.
3. `VulkanFullscreenPass` with `crtCompose.frag`: the frame image through
   the tube optics, into the swap chain image.

The images keep their contents from frame to frame (they are the
phosphor), so the barriers at the start of a frame wait for the previous
one. Resizing recreates them, which erases the tube.

It draws in a window (`attachSurface`) or without one (`attachOffscreen`);
`readShownFrame` works in both.

The compiled shaders are those of vulkan14/build/etc/spir-v: the program adds
that directory to `getSpirvReader` before it attaches.
*/
class VulkanCrtRenderer {
  private:
    VkDevice vkDevice;
    VkPhysicalDevice vkPhysicalDevice;
    VkQueue vkQueue;
    uint32_t queueFamilyIndex;

    VulkanResourceAllocatorDma resourceAllocator;
    VulkanSpirvReader spirvReader;
    VulkanSwapChainFrames frames;
    VulkanCommandPool commandPool;
    VulkanOffscreenRenderTarget storedImage;
    VulkanOffscreenRenderTarget frameImage;
    VulkanOffscreenRenderTarget captureImage;
    VulkanPhosphorDecayPass decayPass;
    VulkanBeamDepositPass depositPass;
    /** Into the swap chain images: with the optics of the tube, and plain */
    VulkanFullscreenPass composePasses[2];
    /** The same into the image of `readShownFrame` */
    VulkanFullscreenPass capturePasses[2];
    VulkanBeamDisplayFileBuffers displayFileBuffers;
    /** What is around the face: into the swap chain, and into the capture */
    VulkanFullscreenPass surroundPass;
    VulkanFullscreenPass captureSurroundPass;
    VulkanTextureResource surroundTexture;
    bool surroundShown;

    bool attached;
    bool offscreen;
    VkExtent2D offscreenExtent;
    /** Sizes of the images, 0 x 0 before they are created */
    VkExtent2D phosphorExtent;
    VkExtent2D captureExtent;
    bool imagesErasePending;
    bool resized;
    uint64_t frameNumber;
    /** Of the last frame, for `readShownFrame` */
    CrtComposeParameters shownCompose;
    VkRect2D shownFace;
    bool shownPlain;

    VulkanCrtRenderer(const VulkanCrtRenderer &);
    VulkanCrtRenderer &operator=(const VulkanCrtRenderer &);

    static bool isSameExtent(const VkExtent2D &a, const VkExtent2D &b);
    static VkClearColorValue getBlack();
    bool createPasses(uint32_t framesInFlight);
    /// BORROW: `passesRef`: two passes, valid during the call; never deleted here.
    bool createComposePasses(VulkanFullscreenPass *passesRef, VkFormat colorFormat,
        VkFormat depthFormat);
    bool createSurroundPass(VulkanFullscreenPass &pass, VkFormat colorFormat, VkFormat depthFormat);
    void preparePhosphorImages(const VkExtent2D &extent);
    void cmdPhosphorBarrier(VkCommandBuffer cmd, VkPipelineStageFlags2 srcStage,
        VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage,
        VkAccessFlags2 dstAccess) const;
    void cmdUpdatePhosphor(VkCommandBuffer cmd, const CrtFrame &frame);

  public:
    VulkanCrtRenderer();

    void init(VkDevice device, VkPhysicalDevice physicalDevice, VkQueue queue,
        uint32_t queueFamilyIndex);
    /** The directories of the compiled shaders are added by the program */
    VulkanSpirvReader &getSpirvReader();

    /** @return false when it cannot draw on that surface */
    bool attachSurface(VkSurfaceKHR surface, uint32_t width, uint32_t height,
        bool vsync);
    /** Without a window: each frame waits for the device */
    bool attachOffscreen(uint32_t width, uint32_t height);
    void resize(uint32_t width, uint32_t height);
    /** True once after attaching and after each change of size: the phosphor is
    erased, and the program calls `CrtDisplay::setWindowSize` */
    bool takeResizedFlag();
    /**
    Shows an image behind the face, stretched to the window: a panel at the
    sides of a square face. It waits for the device: not for every frame.
    @param imageRef null for black
    */
    /// BORROW: `imageRef`: read during the call; never deleted here.
    bool setSurround(const RGBImageUncompressed *imageRef);
    void drawFrame(const CrtFrame &frame);
    /** Before the device is destroyed */
    void destroy();

    /** Size of the window, with the parts out of the face */
    VkExtent2D getExtent() const;

    /**
    The last frame as it is shown, of the size of the window; for captures
    and tests, since it waits for the device.
    */
    /// OWN (return): new image; the caller deletes it. Null without a frame.
    RGBImageUncompressed *readShownFrame();
};

#endif
