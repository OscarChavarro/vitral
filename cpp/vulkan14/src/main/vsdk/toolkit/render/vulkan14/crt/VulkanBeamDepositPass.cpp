#include <cstdio>

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/media/crt/BeamSegment.h"
#include "vsdk/toolkit/render/vulkan14/crt/VulkanBeamDepositPass.h"
#include "vsdk/toolkit/render/vulkan14/dynamicRendering/VulkanRenderingAttachments.h"
#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanGraphicsPipelineGeneratorCombined.h"
#include "vsdk/toolkit/render/vulkan14/shader/VulkanSpirvReader.h"

static const VkShaderStageFlags BEAM_STAGES =
    VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

VulkanBeamDepositPass::VulkanBeamDepositPass()
    : vkDevice(VK_NULL_HANDLE), pipelineLayout(VK_NULL_HANDLE),
      pipeline(VK_NULL_HANDLE)
{
}

bool
VulkanBeamDepositPass::create(VkDevice device, const VulkanSpirvReader &spirvReader)
{
    vkDevice = device;
    VkPushConstantRange range;
    range.stageFlags = BEAM_STAGES;
    range.offset = 0;
    range.size = sizeof(CrtBeamParameters);
    VkPipelineLayoutCreateInfo layoutInfo{
        VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges = &range;
    if (vkCreatePipelineLayout(device, &layoutInfo, nullptr, &pipelineLayout) !=
        VK_SUCCESS) {
        fprintf(stderr, "Beam deposit pipeline layout creation failed\n");
        return false;
    }

    VkShaderModule vertexShader =
        spirvReader.createShaderModule(device, "beamDeposit.vert.spv");
    VkShaderModule fragmentShader =
        spirvReader.createShaderModule(device, "beamDeposit.frag.spv");
    if (vertexShader == VK_NULL_HANDLE || fragmentShader == VK_NULL_HANDLE) {
        fprintf(stderr, "Cannot load beamDeposit.vert.spv / beamDeposit.frag.spv\n");
        vkDestroyShaderModule(device, vertexShader, nullptr);
        vkDestroyShaderModule(device, fragmentShader, nullptr);
        return false;
    }

    VulkanGraphicsPipelineGeneratorCombined generator(device, pipelineLayout);
    java::ArrayList<VkFormat> colorFormats;
    colorFormats.add(PHOSPHOR_FORMAT);
    colorFormats.add(PHOSPHOR_FORMAT);
    generator.setRenderingInfo(colorFormats, VK_FORMAT_UNDEFINED);
    generator.addShader(vertexShader, VK_SHADER_STAGE_VERTEX_BIT);
    generator.addShader(fragmentShader, VK_SHADER_STAGE_FRAGMENT_BIT);

    // One BeamSegment per instance: end points, then timing
    generator.addBindingDescription(
        VulkanGraphicsPipelineState::makeVertexInputBinding(
            0, sizeof(BeamSegment), VK_VERTEX_INPUT_RATE_INSTANCE));
    generator.addAttributeDescription(
        VulkanGraphicsPipelineState::makeVertexInputAttribute(
            0, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 0));
    generator.addAttributeDescription(
        VulkanGraphicsPipelineState::makeVertexInputAttribute(
            1, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 4 * sizeof(float)));

    generator.rasterizationState.cullMode = VK_CULL_MODE_NONE;
    generator.depthStencilState.depthTestEnable = VK_FALSE;
    generator.depthStencilState.depthWriteEnable = VK_FALSE;
    // Light adds up: additive blending of the energy (red, green channels)
    const VkPipelineColorBlendAttachmentState additive =
        VulkanGraphicsPipelineState::makePipelineColorBlendAttachmentState(
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT, VK_TRUE,
            VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_ADD,
            VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_ADD);
    generator.addBlendAttachmentState(additive);
    generator.addBlendAttachmentState(additive);

    pipeline = generator.createPipeline();
    vkDestroyShaderModule(device, vertexShader, nullptr);
    vkDestroyShaderModule(device, fragmentShader, nullptr);
    if (pipeline == VK_NULL_HANDLE) {
        fprintf(stderr, "Beam deposit pipeline creation failed\n");
        return false;
    }
    return true;
}

void
VulkanBeamDepositPass::cmdBeginRendering(VkCommandBuffer cmd,
    VkImageView storedImage, VkImageView frameImage, const VkExtent2D &extent) const
{
    VkClearValue noClear{};
    VkRenderingAttachmentInfo attachments[2];
    attachments[0] = VulkanRenderingAttachments::makeColorAttachmentInfo(
        storedImage, VK_IMAGE_LAYOUT_GENERAL, noClear, VK_ATTACHMENT_LOAD_OP_LOAD);
    attachments[1] = VulkanRenderingAttachments::makeColorAttachmentInfo(
        frameImage, VK_IMAGE_LAYOUT_GENERAL, noClear, VK_ATTACHMENT_LOAD_OP_LOAD);
    // VulkanRenderingAttachments::makeRenderingInfo has a single color
    // attachment: the two phosphor images need the struct by hand.
    VkRenderingInfo renderingInfo{VK_STRUCTURE_TYPE_RENDERING_INFO};
    renderingInfo.renderArea.offset.x = 0;
    renderingInfo.renderArea.offset.y = 0;
    renderingInfo.renderArea.extent = extent;
    renderingInfo.layerCount = 1;
    renderingInfo.colorAttachmentCount = 2;
    renderingInfo.pColorAttachments = attachments;
    vkCmdBeginRendering(cmd, &renderingInfo);

    VkViewport viewport;
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<float>(extent.width);
    viewport.height = static_cast<float>(extent.height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(cmd, 0, 1, &viewport);
    VkRect2D scissor;
    scissor.offset.x = 0;
    scissor.offset.y = 0;
    scissor.extent = extent;
    vkCmdSetScissor(cmd, 0, 1, &scissor);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
}

void
VulkanBeamDepositPass::cmdDraw(VkCommandBuffer cmd, VkBuffer segments,
    uint32_t first, uint32_t count, const CrtBeamParameters &pushConstants) const
{
    if (segments == VK_NULL_HANDLE || count == 0) {
        return;
    }
    const VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &segments, &offset);
    vkCmdPushConstants(cmd, pipelineLayout, BEAM_STAGES, 0,
        sizeof(CrtBeamParameters), &pushConstants);
    vkCmdDraw(cmd, 6, count, 0, first);
}

void
VulkanBeamDepositPass::cmdEndRendering(VkCommandBuffer cmd) const
{
    vkCmdEndRendering(cmd);
}

void
VulkanBeamDepositPass::destroy()
{
    if (vkDevice == VK_NULL_HANDLE) {
        return;
    }
    vkDestroyPipeline(vkDevice, pipeline, nullptr);
    vkDestroyPipelineLayout(vkDevice, pipelineLayout, nullptr);
    pipeline = VK_NULL_HANDLE;
    pipelineLayout = VK_NULL_HANDLE;
    vkDevice = VK_NULL_HANDLE;
}
