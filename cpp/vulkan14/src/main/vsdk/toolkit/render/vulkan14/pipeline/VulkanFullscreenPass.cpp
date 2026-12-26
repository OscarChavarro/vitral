#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanFullscreenPass.h"
#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanGraphicsPipelineGeneratorCombined.h"

VulkanFullscreenPass::VulkanFullscreenPass()
    : vkDevice(VK_NULL_HANDLE), pushConstantSize(0),
      descriptorSetLayout(VK_NULL_HANDLE), input{}, pipelineLayout(VK_NULL_HANDLE),
      pipeline(VK_NULL_HANDLE)
{
}

bool
VulkanFullscreenPass::create(VkDevice device, VkShaderModule vertexShader,
    VkShaderModule fragmentShader, VkFormat colorFormat, VkFormat depthFormat,
    uint32_t inPushConstantSize)
{
    vkDevice = device;
    pushConstantSize = inPushConstantSize;

    bindings.clear();
    bindings.addBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1,
        VK_SHADER_STAGE_FRAGMENT_BIT);
    descriptorSetLayout = bindings.createPushLayout(device);

    VkPushConstantRange pushConstantRange;
    pushConstantRange.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    pushConstantRange.offset = 0;
    pushConstantRange.size = pushConstantSize;
    VkPipelineLayoutCreateInfo layoutInfo{
        VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    layoutInfo.setLayoutCount = 1;
    layoutInfo.pSetLayouts = &descriptorSetLayout;
    layoutInfo.pushConstantRangeCount = pushConstantSize > 0 ? 1 : 0;
    layoutInfo.pPushConstantRanges =
        pushConstantSize > 0 ? &pushConstantRange : nullptr;
    if (vkCreatePipelineLayout(device, &layoutInfo, nullptr, &pipelineLayout) !=
        VK_SUCCESS) {
        return false;
    }

    VulkanGraphicsPipelineGeneratorCombined generator(device, pipelineLayout);
    java::ArrayList<VkFormat> colorFormats;
    colorFormats.add(colorFormat);
    generator.setRenderingInfo(colorFormats, depthFormat, depthFormat);
    generator.addShader(vertexShader, VK_SHADER_STAGE_VERTEX_BIT);
    generator.addShader(fragmentShader, VK_SHADER_STAGE_FRAGMENT_BIT);
    generator.rasterizationState.cullMode = VK_CULL_MODE_NONE;
    pipeline = generator.createPipeline();
    return pipeline != VK_NULL_HANDLE;
}

void
VulkanFullscreenPass::setInput(const VkDescriptorImageInfo &image)
{
    input = image;
}

void
VulkanFullscreenPass::cmdDraw(VkCommandBuffer cmd, const VkExtent2D &extent,
    const void *pushConstants) const
{
    VkRect2D area;
    area.offset.x = 0;
    area.offset.y = 0;
    area.extent = extent;
    cmdDraw(cmd, area, pushConstants);
}

void
VulkanFullscreenPass::cmdDraw(VkCommandBuffer cmd, const VkRect2D &area,
    const void *pushConstants) const
{
    VkViewport viewport;
    viewport.x = static_cast<float>(area.offset.x);
    viewport.y = static_cast<float>(area.offset.y);
    viewport.width = static_cast<float>(area.extent.width);
    viewport.height = static_cast<float>(area.extent.height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(cmd, 0, 1, &viewport);

    vkCmdSetScissor(cmd, 0, 1, &area);

    if (pushConstantSize > 0 && pushConstants != nullptr) {
        vkCmdPushConstants(cmd, pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0,
            pushConstantSize, pushConstants);
    }
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    const VkWriteDescriptorSet write =
        bindings.makeWrite(VK_NULL_HANDLE, 0, &input);
    vkCmdPushDescriptorSet(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
        pipelineLayout, 0, 1, &write);
    vkCmdDraw(cmd, 3, 1, 0, 0);
}

void
VulkanFullscreenPass::destroy()
{
    if (vkDevice == VK_NULL_HANDLE) {
        return;
    }
    vkDestroyPipeline(vkDevice, pipeline, nullptr);
    vkDestroyPipelineLayout(vkDevice, pipelineLayout, nullptr);
    vkDestroyDescriptorSetLayout(vkDevice, descriptorSetLayout, nullptr);
    pipeline = VK_NULL_HANDLE;
    pipelineLayout = VK_NULL_HANDLE;
    descriptorSetLayout = VK_NULL_HANDLE;
}

VkPipeline
VulkanFullscreenPass::getPipeline() const
{
    return pipeline;
}
