#include <cstdio>

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/media/crt/BeamDisplayFile.h"
#include "vsdk/toolkit/media/crt/CrtFace.h"
#include "vsdk/toolkit/media/crt/CrtFrame.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/render/vulkan14/crt/VulkanCrtRenderer.h"
#include "vsdk/toolkit/render/vulkan14/dynamicRendering/VulkanRenderingAttachments.h"
#include "vsdk/toolkit/render/vulkan14/image/VulkanImageReader.h"
#include "vsdk/toolkit/render/vulkan14/image/VulkanImages.h"

static const VkFormat CAPTURE_FORMAT = VK_FORMAT_B8G8R8A8_UNORM;

VulkanCrtRenderer::VulkanCrtRenderer()
    : vkDevice(VK_NULL_HANDLE), vkPhysicalDevice(VK_NULL_HANDLE),
      vkQueue(VK_NULL_HANDLE), queueFamilyIndex(0), surroundShown(false), attached(false),
      offscreen(false), offscreenExtent{}, phosphorExtent{}, captureExtent{},
      imagesErasePending(true), resized(false), frameNumber(0), shownFace{}, shownPlain(false)
{
}

void
VulkanCrtRenderer::init(VkDevice device, VkPhysicalDevice physicalDevice,
    VkQueue queue, uint32_t inQueueFamilyIndex)
{
    vkDevice = device;
    vkPhysicalDevice = physicalDevice;
    vkQueue = queue;
    queueFamilyIndex = inQueueFamilyIndex;
    resourceAllocator.init(device, physicalDevice);
    const VkImageUsageFlags usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT;
    storedImage.init(device, physicalDevice, queueFamilyIndex, &resourceAllocator,
        VulkanBeamDepositPass::PHOSPHOR_FORMAT, false, usage);
    frameImage.init(device, physicalDevice, queueFamilyIndex, &resourceAllocator,
        VulkanBeamDepositPass::PHOSPHOR_FORMAT, false, usage);
    captureImage.init(device, physicalDevice, queueFamilyIndex, &resourceAllocator,
        CAPTURE_FORMAT, false);
}

VulkanSpirvReader &
VulkanCrtRenderer::getSpirvReader()
{
    return spirvReader;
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
    offscreen = false;
    attached = createPasses(frames.getImageCount()) &&
        createComposePasses(composePasses, frames.getColorFormat(), frames.getDepthFormat()) &&
        createSurroundPass(surroundPass, frames.getColorFormat(), frames.getDepthFormat());
    return attached;
}

bool
VulkanCrtRenderer::attachOffscreen(uint32_t width, uint32_t height)
{
    if (width == 0 || height == 0) {
        return false;
    }
    offscreen = true;
    offscreenExtent.width = width;
    offscreenExtent.height = height;
    attached = createPasses(1);
    return attached;
}

bool
VulkanCrtRenderer::createPasses(uint32_t framesInFlight)
{
    commandPool.init(
        vkDevice, queueFamilyIndex, VK_COMMAND_POOL_CREATE_TRANSIENT_BIT, vkQueue);
    displayFileBuffers.init(&resourceAllocator, framesInFlight);
    resized = true;
    return decayPass.create(vkDevice, spirvReader) &&
        depositPass.create(vkDevice, spirvReader) &&
        createComposePasses(capturePasses, CAPTURE_FORMAT, VK_FORMAT_UNDEFINED) &&
        createSurroundPass(captureSurroundPass, CAPTURE_FORMAT, VK_FORMAT_UNDEFINED);
}

bool
VulkanCrtRenderer::createComposePasses(
    VulkanFullscreenPass *passesRef, VkFormat colorFormat, VkFormat depthFormat)
{
    static const char *const FRAGMENT_SHADERS[2] = {
        "crtCompose.frag.spv", "crtCompose.frag.plain.spv"};
    VkShaderModule vertexShader =
        spirvReader.createShaderModule(vkDevice, "passthrough.vert.spv");
    bool created = vertexShader != VK_NULL_HANDLE;
    for (int i = 0; i < 2 && created; i++) {
        VkShaderModule fragmentShader =
            spirvReader.createShaderModule(vkDevice, FRAGMENT_SHADERS[i]);
        created = fragmentShader != VK_NULL_HANDLE &&
            passesRef[i].create(vkDevice, vertexShader, fragmentShader, colorFormat,
                depthFormat, sizeof(CrtComposeParameters));
        vkDestroyShaderModule(vkDevice, fragmentShader, nullptr);
    }
    vkDestroyShaderModule(vkDevice, vertexShader, nullptr);
    if (!created) {
        fprintf(stderr, "Tube optics pipeline creation failed\n");
    }
    return created;
}

bool
VulkanCrtRenderer::createSurroundPass(VulkanFullscreenPass &pass, VkFormat colorFormat, VkFormat depthFormat)
{
    VkShaderModule vertexShader = spirvReader.createShaderModule(vkDevice, "passthrough.vert.spv");
    VkShaderModule fragmentShader = spirvReader.createShaderModule(vkDevice, "crtSurround.frag.spv");
    const bool created = vertexShader != VK_NULL_HANDLE && fragmentShader != VK_NULL_HANDLE &&
        pass.create(vkDevice, vertexShader, fragmentShader, colorFormat, depthFormat);
    vkDestroyShaderModule(vkDevice, fragmentShader, nullptr);
    vkDestroyShaderModule(vkDevice, vertexShader, nullptr);
    if (!created) {
        fprintf(stderr, "Pipeline of the surroundings of the tube: creation failed\n");
    }
    return created;
}

bool
VulkanCrtRenderer::setSurround(const RGBImageUncompressed *imageRef)
{
    if (!attached) {
        return false;
    }
    vkDeviceWaitIdle(vkDevice);
    if (surroundShown) {
        resourceAllocator.destroy(surroundTexture);
        surroundShown = false;
    }
    if (imageRef == nullptr || imageRef->getXSize() < 1 || imageRef->getYSize() < 1) {
        return imageRef == nullptr;
    }
    VkExtent2D size;
    size.width = static_cast<uint32_t>(imageRef->getXSize());
    size.height = static_cast<uint32_t>(imageRef->getYSize());
    java::ArrayList<unsigned char> texels(4L * size.width * size.height);
    for (int y = 0; y < imageRef->getYSize(); y++) {
        for (int x = 0; x < imageRef->getXSize(); x++) {
            const RGBPixel *pixelRef = imageRef->getPixel(x, y);
            texels.add(static_cast<unsigned char>(pixelRef->getR()));
            texels.add(static_cast<unsigned char>(pixelRef->getG()));
            texels.add(static_cast<unsigned char>(pixelRef->getB()));
            texels.add(255);
        }
    }
    const VkImageCreateInfo imageInfo = VulkanImages::makeImage2DCreateInfo(size);
    VkCommandBuffer cmd = commandPool.createCommandBuffer();
    const VulkanImageResource image = resourceAllocator.createImage(
        cmd, static_cast<size_t>(texels.size()), ArrayListStorage::data(texels), imageInfo);
    commandPool.submitAndWait(cmd);
    resourceAllocator.finalizeAndReleaseStaging();
    VkSamplerCreateInfo samplerInfo{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;
    surroundTexture = resourceAllocator.createTexture(
        image, VulkanImages::makeImageViewCreateInfo(image.image, imageInfo), samplerInfo);
    surroundTexture.descriptor.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    surroundPass.setInput(surroundTexture.descriptor);
    captureSurroundPass.setInput(surroundTexture.descriptor);
    surroundShown = true;
    return true;
}

bool
VulkanCrtRenderer::isSameExtent(const VkExtent2D &a, const VkExtent2D &b)
{
    return a.width == b.width && a.height == b.height;
}

VkClearColorValue
VulkanCrtRenderer::getBlack()
{
    VkClearColorValue black;
    black.float32[0] = 0.0f;
    black.float32[1] = 0.0f;
    black.float32[2] = 0.0f;
    black.float32[3] = 1.0f;
    return black;
}

/** The images of the face have its size: a new size erases the tube */
void
VulkanCrtRenderer::preparePhosphorImages(const VkExtent2D &extent)
{
    if (isSameExtent(phosphorExtent, extent)) {
        return;
    }
    vkDeviceWaitIdle(vkDevice);
    storedImage.create(extent);
    frameImage.create(extent);
    phosphorExtent = extent;
    for (int i = 0; i < 2; i++) {
        composePasses[i].setInput(frameImage.getColor().descriptor);
        capturePasses[i].setInput(frameImage.getColor().descriptor);
    }
    imagesErasePending = true;
}

void
VulkanCrtRenderer::resize(uint32_t width, uint32_t height)
{
    if (!attached || width == 0 || height == 0) {
        return;
    }
    VkExtent2D wanted;
    wanted.width = width;
    wanted.height = height;
    if (isSameExtent(getExtent(), wanted)) {
        return;
    }
    if (offscreen) {
        offscreenExtent = wanted;
    }
    else {
        frames.resize(width, height);
    }
    shownFace = VkRect2D{};
    imagesErasePending = true;
    resized = true;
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
    return offscreen ? offscreenExtent : frames.getExtent();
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

/** Decay and beam deposit: the frame image is then ready for `crtCompose.frag` */
void
VulkanCrtRenderer::cmdUpdatePhosphor(VkCommandBuffer cmd, const CrtFrame &frame)
{
    const VkExtent2D extent = phosphorExtent;

    // 1. Phosphor decay. The previous frame wrote the images as color
    // attachments and sampled the frame image in the compose pass.
    cmdPhosphorBarrier(cmd,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT |
            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
        VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    CrtDecayParameters decay = frame.getDecay();
    decay.extent[0] = static_cast<int32_t>(extent.width);
    decay.extent[1] = static_cast<int32_t>(extent.height);
    if (imagesErasePending) {
        decay.flags |= CrtDecayParameters::ERASE | CrtDecayParameters::ERASE_BURN |
            CrtDecayParameters::ERASE_HISTORY;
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
    CrtBeamParameters beam = frame.getBeam();
    beam.extent[0] = static_cast<float>(extent.width);
    beam.extent[1] = static_cast<float>(extent.height);
    for (long int i = 0; i < frame.getDraws().size(); i++) {
        const BeamDraw &draw = frame.getDraws().get(i);
        VkBuffer buffer = displayFileBuffers.getBuffer(draw.getFile(), frameNumber);
        // Shown but not stored: nothing for the slow component
        beam.slowFraction = draw.isStored() ? frame.getBeam().slowFraction : 0.0f;
        beam.windowStart = static_cast<float>(draw.getWindowStart());
        beam.windowEnd = static_cast<float>(draw.getWindowEnd());
        beam.frameEnd = static_cast<float>(draw.getFrameEnd());
        depositPass.cmdDraw(cmd, buffer, static_cast<uint32_t>(draw.getFirst()),
            static_cast<uint32_t>(draw.getCount()), beam);
    }
    depositPass.cmdEndRendering(cmd);
    displayFileBuffers.collect(frameNumber);

    cmdPhosphorBarrier(cmd, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
}

void
VulkanCrtRenderer::drawFrame(const CrtFrame &frame)
{
    if (!attached) {
        return;
    }
    frameNumber++;
    const VkExtent2D extent = getExtent();
    const CrtFace face(static_cast<int>(extent.width),
        static_cast<int>(extent.height), frame.isSquareFace());
    shownFace.offset.x = face.getX();
    shownFace.offset.y = face.getY();
    shownFace.extent.width = static_cast<uint32_t>(face.getWidth());
    shownFace.extent.height = static_cast<uint32_t>(face.getHeight());
    shownCompose = frame.getCompose();
    shownPlain = frame.isPlain();
    preparePhosphorImages(shownFace.extent);

    if (offscreen) {
        // The optics are computed by `readShownFrame`
        VkCommandBuffer cmd = commandPool.createCommandBuffer();
        cmdUpdatePhosphor(cmd, frame);
        commandPool.submitAndWait(cmd);
        return;
    }
    VkCommandBuffer cmd = frames.beginFrame();
    cmdUpdatePhosphor(cmd, frame);
    frames.cmdBeginRendering(cmd, getBlack());
    if (surroundShown) {
        surroundPass.cmdDraw(cmd, extent);
    }
    composePasses[shownPlain ? 1 : 0].cmdDraw(cmd, shownFace, &shownCompose);
    frames.cmdEndRendering(cmd);
    frames.endFrame();
}

RGBImageUncompressed *
VulkanCrtRenderer::readShownFrame()
{
    if (!attached || shownFace.extent.width == 0) {
        return nullptr;
    }
    const VkExtent2D extent = getExtent();
    if (!isSameExtent(captureExtent, extent)) {
        // Nothing uses it: every capture waits for the device
        captureImage.create(extent);
        captureExtent = extent;
    }
    VkClearValue clear{};
    clear.color = getBlack();
    VkRenderingAttachmentInfo attachment =
        VulkanRenderingAttachments::makeColorAttachmentInfo(
            captureImage.getColor().descriptor.imageView, VK_IMAGE_LAYOUT_GENERAL,
            clear, VK_ATTACHMENT_LOAD_OP_CLEAR);
    VkRenderingInfo renderingInfo{VK_STRUCTURE_TYPE_RENDERING_INFO};
    renderingInfo.renderArea.extent = extent;
    renderingInfo.layerCount = 1;
    renderingInfo.colorAttachmentCount = 1;
    renderingInfo.pColorAttachments = &attachment;
    VkCommandBuffer cmd = commandPool.createCommandBuffer();
    vkCmdBeginRendering(cmd, &renderingInfo);
    if (surroundShown) {
        captureSurroundPass.cmdDraw(cmd, extent);
    }
    capturePasses[shownPlain ? 1 : 0].cmdDraw(cmd, shownFace, &shownCompose);
    vkCmdEndRendering(cmd);
    commandPool.submitAndWait(cmd);
    return VulkanImageReader::readColor(vkDevice, vkPhysicalDevice, vkQueue,
        queueFamilyIndex, captureImage.getColor().image, CAPTURE_FORMAT, extent);
}

void
VulkanCrtRenderer::destroy()
{
    if (vkDevice == VK_NULL_HANDLE) {
        return;
    }
    vkDeviceWaitIdle(vkDevice);
    displayFileBuffers.destroy();
    for (int i = 0; i < 2; i++) {
        composePasses[i].destroy();
        capturePasses[i].destroy();
    }
    if (surroundShown) {
        resourceAllocator.destroy(surroundTexture);
        surroundShown = false;
    }
    surroundPass.destroy();
    captureSurroundPass.destroy();
    depositPass.destroy();
    decayPass.destroy();
    storedImage.destroy();
    frameImage.destroy();
    captureImage.destroy();
    commandPool.deinit();
    frames.deinit();
    resourceAllocator.deinit();
    phosphorExtent = VkExtent2D{};
    captureExtent = VkExtent2D{};
    shownFace = VkRect2D{};
    attached = false;
    vkDevice = VK_NULL_HANDLE;
}
