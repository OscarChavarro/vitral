#include <cstdio>

#include "java/util/ArrayList.txx"

#include "model/DisplayFile.h"
#include "render/CrtFrame.h"
#include "render/VulkanCrtRenderer.h"
#include "vsdk/toolkit/render/vulkan14/dynamicRendering/VulkanRenderingAttachments.h"

/** Compiled shaders, relative to the program working directory */
static const char *SPIRV_DIRECTORY = "build/etc/spir-v";

VulkanCrtRenderer::VulkanCrtRenderer()
    : vkDevice(VK_NULL_HANDLE), vkPhysicalDevice(VK_NULL_HANDLE),
      vkQueue(VK_NULL_HANDLE), queueFamilyIndex(0), surfaceAttached(false),
      imagesErasePending(true), resized(false), frameNumber(0)
{
}

void
VulkanCrtRenderer::init(VkDevice device, VkPhysicalDevice physicalDevice,
    VkQueue queue, uint32_t inQueueFamilyIndex,
    const java::ArrayList<java::String> &searchPaths)
{
    vkDevice = device;
    vkPhysicalDevice = physicalDevice;
    vkQueue = queue;
    queueFamilyIndex = inQueueFamilyIndex;
    spirvReader.clearSearchPaths();
    for (long int i = 0; i < searchPaths.size(); i++) {
        spirvReader.addSearchPath(searchPaths.get(i) + "/" + SPIRV_DIRECTORY);
    }
    resourceAllocator.init(device, physicalDevice);
    const VkImageUsageFlags usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT;
    storedImage.init(device, physicalDevice, queueFamilyIndex, &resourceAllocator,
        VulkanBeamDepositPass::PHOSPHOR_FORMAT, false, usage);
    frameImage.init(device, physicalDevice, queueFamilyIndex, &resourceAllocator,
        VulkanBeamDepositPass::PHOSPHOR_FORMAT, false, usage);
}

bool
VulkanCrtRenderer::attachSurface(
    VkSurfaceKHR surface, uint32_t width, uint32_t height, bool vsync)
{
    if (!frames.init(vkDevice, vkPhysicalDevice, vkQueue, queueFamilyIndex,
            surface, width, height, VK_FORMAT_B8G8R8A8_UNORM, VK_FORMAT_UNDEFINED,
            vsync)) {
        return false;
    }
    displayFileBuffers.init(&resourceAllocator, frames.getImageCount());
    if (!decayPass.create(vkDevice, spirvReader) ||
        !depositPass.create(vkDevice, spirvReader)) {
        return false;
    }
    VkShaderModule vertexShader =
        spirvReader.createShaderModule(vkDevice, "crtFullscreen.vert.spv");
    VkShaderModule fragmentShader =
        spirvReader.createShaderModule(vkDevice, "crtCompose.frag.spv");
    bool created = vertexShader != VK_NULL_HANDLE && fragmentShader != VK_NULL_HANDLE;
    if (!created) {
        fprintf(stderr, "Cannot load crtFullscreen.vert.spv / crtCompose.frag.spv\n");
    }
    else {
        created = composePass.create(vkDevice, vertexShader, fragmentShader,
            frames.getColorFormat(), frames.getDepthFormat(),
            sizeof(PushConstantCompose));
    }
    vkDestroyShaderModule(vkDevice, vertexShader, nullptr);
    vkDestroyShaderModule(vkDevice, fragmentShader, nullptr);
    if (!created) {
        return false;
    }
    createPhosphorImages(frames.getExtent());
    surfaceAttached = true;
    return true;
}

void
VulkanCrtRenderer::createPhosphorImages(const VkExtent2D &extent)
{
    storedImage.create(extent);
    frameImage.create(extent);
    composePass.setInput(frameImage.getColor().descriptor);
    imagesErasePending = true;
    resized = true;
}

void
VulkanCrtRenderer::resize(uint32_t width, uint32_t height)
{
    if (!surfaceAttached || width == 0 || height == 0) {
        return;
    }
    const VkExtent2D current = frames.getExtent();
    if (current.width == width && current.height == height) {
        return;
    }
    // frames.resize waits for the device: the images are no longer in use
    const VkExtent2D extent = frames.resize(width, height);
    createPhosphorImages(extent);
}

bool
VulkanCrtRenderer::takeResizedFlag()
{
    const bool value = resized;
    resized = false;
    return value;
}

VkExtent2D
VulkanCrtRenderer::getExtent() const
{
    return frames.getExtent();
}

void
VulkanCrtRenderer::cmdPhosphorBarrier(VkCommandBuffer cmd,
    VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
    VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess) const
{
    VkImageMemoryBarrier2 barriers[2];
    barriers[0] = VulkanRenderingAttachments::makeImageBarrier2(
        storedImage.getColor().image, VK_IMAGE_LAYOUT_GENERAL,
        VK_IMAGE_LAYOUT_GENERAL, srcStage, srcAccess, dstStage, dstAccess,
        VK_IMAGE_ASPECT_COLOR_BIT);
    barriers[1] = VulkanRenderingAttachments::makeImageBarrier2(
        frameImage.getColor().image, VK_IMAGE_LAYOUT_GENERAL,
        VK_IMAGE_LAYOUT_GENERAL, srcStage, srcAccess, dstStage, dstAccess,
        VK_IMAGE_ASPECT_COLOR_BIT);
    VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.imageMemoryBarrierCount = 2;
    dependency.pImageMemoryBarriers = barriers;
    vkCmdPipelineBarrier2(cmd, &dependency);
}

void
VulkanCrtRenderer::drawFrame(const CrtFrame &frame)
{
    if (!surfaceAttached) {
        return;
    }
    frameNumber++;
    const VkExtent2D extent = frames.getExtent();
    VkCommandBuffer cmd = frames.beginFrame();

    // 1. Phosphor decay. The previous frame wrote the images as color
    // attachments and sampled the frame image in the compose pass.
    cmdPhosphorBarrier(cmd,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT |
            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
        VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    PushConstantDecay decay = frame.decay;
    decay.extent[0] = static_cast<int32_t>(extent.width);
    decay.extent[1] = static_cast<int32_t>(extent.height);
    if (imagesErasePending) {
        decay.flags |= PushConstantDecay::ERASE | PushConstantDecay::ERASE_BURN |
            PushConstantDecay::ERASE_HISTORY;
        imagesErasePending = false;
    }
    decayPass.cmdDispatch(cmd, storedImage.getColor().descriptor.imageView,
        frameImage.getColor().descriptor.imageView, decay);

    // 2. Beam deposit
    cmdPhosphorBarrier(cmd, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
        VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    depositPass.cmdBeginRendering(cmd, storedImage.getColor().descriptor.imageView,
        frameImage.getColor().descriptor.imageView, extent);
    PushConstantBeam beam = frame.beam;
    beam.extent[0] = static_cast<float>(extent.width);
    beam.extent[1] = static_cast<float>(extent.height);
    for (long int i = 0; i < frame.draws.size(); i++) {
        const BeamDraw &draw = frame.draws.get(i);
        VkBuffer buffer = displayFileBuffers.getBuffer(draw.file, frameNumber);
        beam.windowStart = static_cast<float>(draw.windowStart);
        beam.windowEnd = static_cast<float>(draw.windowEnd);
        beam.frameEnd = static_cast<float>(draw.frameEnd);
        depositPass.cmdDraw(cmd, buffer, static_cast<uint32_t>(draw.first),
            static_cast<uint32_t>(draw.count), beam);
    }
    depositPass.cmdEndRendering(cmd);
    displayFileBuffers.collect(frameNumber);

    // 3. Tube optics into the swap chain image
    cmdPhosphorBarrier(cmd, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    VkClearColorValue clear;
    clear.float32[0] = 0.0f;
    clear.float32[1] = 0.0f;
    clear.float32[2] = 0.0f;
    clear.float32[3] = 1.0f;
    frames.cmdBeginRendering(cmd, clear);
    composePass.cmdDraw(cmd, extent, &frame.compose);
    frames.cmdEndRendering(cmd);
    frames.endFrame();
}

void
VulkanCrtRenderer::destroy()
{
    if (vkDevice == VK_NULL_HANDLE) {
        return;
    }
    vkDeviceWaitIdle(vkDevice);
    displayFileBuffers.destroy();
    composePass.destroy();
    depositPass.destroy();
    decayPass.destroy();
    storedImage.destroy();
    frameImage.destroy();
    frames.deinit();
    resourceAllocator.deinit();
    surfaceAttached = false;
    vkDevice = VK_NULL_HANDLE;
}
