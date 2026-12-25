#ifndef __VULKAN_RENDERING_ATTACHMENTS__
#define __VULKAN_RENDERING_ATTACHMENTS__

#include <vulkan/vulkan_core.h>

class VulkanRenderingAttachments {
  public:

    static VkRenderingAttachmentInfo
    makeColorAttachmentInfo(VkImageView imageView, VkImageLayout imageLayout,
        const VkClearValue &clearValue,
        VkAttachmentLoadOp loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        VkAttachmentStoreOp storeOp = VK_ATTACHMENT_STORE_OP_STORE)
    {
        VkRenderingAttachmentInfo attachment{
            VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        attachment.imageView = imageView;
        attachment.imageLayout = imageLayout;
        attachment.loadOp = loadOp;
        attachment.storeOp = storeOp;
        attachment.clearValue = clearValue;
        return attachment;
    }

    static VkRenderingAttachmentInfo
    makeDepthAttachmentInfo(VkImageView imageView, VkImageLayout imageLayout,
        const VkClearValue &clearValue,
        VkAttachmentLoadOp loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        VkAttachmentStoreOp storeOp = VK_ATTACHMENT_STORE_OP_STORE)
    {
        VkRenderingAttachmentInfo attachment{
            VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        attachment.imageView = imageView;
        attachment.imageLayout = imageLayout;
        attachment.loadOp = loadOp;
        attachment.storeOp = storeOp;
        attachment.clearValue = clearValue;
        return attachment;
    }

    static VkRenderingInfo
    makeRenderingInfo(const VkRect2D &renderArea,
        const VkRenderingAttachmentInfo &colorAttachment,
        const VkRenderingAttachmentInfo *depthAttachment = nullptr)
    {
        VkRenderingInfo renderingInfo{VK_STRUCTURE_TYPE_RENDERING_INFO};
        renderingInfo.renderArea = renderArea;
        renderingInfo.layerCount = 1;
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.pColorAttachments = &colorAttachment;
        renderingInfo.pDepthAttachment = depthAttachment;
        renderingInfo.pStencilAttachment = depthAttachment;
        return renderingInfo;
    }

    static VkImageMemoryBarrier2
    makeImageBarrier2(VkImage image, VkImageLayout oldLayout,
        VkImageLayout newLayout, VkPipelineStageFlags2 srcStageMask,
        VkAccessFlags2 srcAccessMask, VkPipelineStageFlags2 dstStageMask,
        VkAccessFlags2 dstAccessMask, VkImageAspectFlags aspectMask)
    {
        VkImageMemoryBarrier2 barrier{
            VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        barrier.srcStageMask = srcStageMask;
        barrier.srcAccessMask = srcAccessMask;
        barrier.dstStageMask = dstStageMask;
        barrier.dstAccessMask = dstAccessMask;
        barrier.oldLayout = oldLayout;
        barrier.newLayout = newLayout;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = image;
        barrier.subresourceRange = {aspectMask, 0, 1, 0, 1};
        return barrier;
    }

    static void
    cmdPipelineBarrier2(VkCommandBuffer cmdBuf, const VkImageMemoryBarrier2 &barrier)
    {
        VkDependencyInfo dependencyInfo{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dependencyInfo.imageMemoryBarrierCount = 1;
        dependencyInfo.pImageMemoryBarriers = &barrier;
        vkCmdPipelineBarrier2(cmdBuf, &dependencyInfo);
    }

    static void
    cmdTransitionForPresentationRendering(VkCommandBuffer cmdBuf, VkImage image,
        VkImageLayout oldLayout)
    {
        const VkImageMemoryBarrier2 barrier = makeImageBarrier2(image, oldLayout,
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT,
            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT |
                VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            VK_IMAGE_ASPECT_COLOR_BIT);
        cmdPipelineBarrier2(cmdBuf, barrier);
    }

    static void
    cmdTransitionForPresent(VkCommandBuffer cmdBuf, VkImage image)
    {
        const VkImageMemoryBarrier2 barrier = makeImageBarrier2(image,
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT,
            VK_IMAGE_ASPECT_COLOR_BIT);
        cmdPipelineBarrier2(cmdBuf, barrier);
    }

    /**
    Makes the writes of a storage image (left in VK_IMAGE_LAYOUT_GENERAL)
    visible to sampled reads of a later fragment shader, for example a ray
    tracing (VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR) or compute
    (VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT) pass followed by a fullscreen
    pass.
    */
    static void
    cmdTransitionStorageImageForSampling(VkCommandBuffer cmdBuf, VkImage image,
        VkPipelineStageFlags2 writerStage)
    {
        const VkImageMemoryBarrier2 barrier = makeImageBarrier2(image,
            VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL, writerStage,
            VK_ACCESS_2_SHADER_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
            VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        cmdPipelineBarrier2(cmdBuf, barrier);
    }

};

#endif
