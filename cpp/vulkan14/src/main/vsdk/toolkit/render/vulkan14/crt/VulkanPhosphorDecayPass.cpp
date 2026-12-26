#include <cstdio>

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/render/vulkan14/crt/VulkanPhosphorDecayPass.h"
#include "vsdk/toolkit/render/vulkan14/shader/VulkanSpirvReader.h"

VulkanPhosphorDecayPass::VulkanPhosphorDecayPass()
    : vkDevice(VK_NULL_HANDLE), descriptorSetLayout(VK_NULL_HANDLE),
      pipelineLayout(VK_NULL_HANDLE), pipeline(VK_NULL_HANDLE)
{
}

bool
VulkanPhosphorDecayPass::create(
    VkDevice device, const VulkanSpirvReader &spirvReader)
{
    vkDevice = device;
    bindings.clear();
    bindings.addBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1,
        VK_SHADER_STAGE_COMPUTE_BIT);
    bindings.addBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1,
        VK_SHADER_STAGE_COMPUTE_BIT);
    descriptorSetLayout = bindings.createPushLayout(device);

    VkPushConstantRange range;
    range.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    range.offset = 0;
    range.size = sizeof(CrtDecayParameters);
    VkPipelineLayoutCreateInfo layoutInfo{
        VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    layoutInfo.setLayoutCount = 1;
    layoutInfo.pSetLayouts = &descriptorSetLayout;
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges = &range;
    if (vkCreatePipelineLayout(device, &layoutInfo, nullptr, &pipelineLayout) !=
        VK_SUCCESS) {
        fprintf(stderr, "Phosphor decay pipeline layout creation failed\n");
        return false;
    }

    VkShaderModule module =
        spirvReader.createShaderModule(device, "phosphorDecay.comp.spv");
    if (module == VK_NULL_HANDLE) {
        fprintf(stderr, "Cannot load phosphorDecay.comp.spv\n");
        return false;
    }
    VkComputePipelineCreateInfo pipelineInfo{
        VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    pipelineInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    pipelineInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    pipelineInfo.stage.module = module;
    pipelineInfo.stage.pName = "main";
    pipelineInfo.layout = pipelineLayout;
    const VkResult result = vkCreateComputePipelines(
        device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);
    vkDestroyShaderModule(device, module, nullptr);
    if (result != VK_SUCCESS) {
        fprintf(stderr, "Phosphor decay pipeline creation failed\n");
        return false;
    }
    return true;
}

void
VulkanPhosphorDecayPass::cmdDispatch(VkCommandBuffer cmd,
    VkImageView storedImage, VkImageView frameImage,
    const CrtDecayParameters &pushConstants) const
{
    VkDescriptorImageInfo images[2];
    images[0].sampler = VK_NULL_HANDLE;
    images[0].imageView = storedImage;
    images[0].imageLayout = VK_IMAGE_LAYOUT_GENERAL;
    images[1] = images[0];
    images[1].imageView = frameImage;
    VkWriteDescriptorSet writes[2];
    writes[0] = bindings.makeWrite(VK_NULL_HANDLE, 0, &images[0]);
    writes[1] = bindings.makeWrite(VK_NULL_HANDLE, 1, &images[1]);

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
    vkCmdPushDescriptorSet(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipelineLayout,
        0, 2, writes);
    vkCmdPushConstants(cmd, pipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0,
        sizeof(CrtDecayParameters), &pushConstants);
    const uint32_t groupsX = (static_cast<uint32_t>(pushConstants.extent[0]) +
        WORKGROUP_SIZE - 1) / WORKGROUP_SIZE;
    const uint32_t groupsY = (static_cast<uint32_t>(pushConstants.extent[1]) +
        WORKGROUP_SIZE - 1) / WORKGROUP_SIZE;
    vkCmdDispatch(cmd, groupsX, groupsY, 1);
}

void
VulkanPhosphorDecayPass::destroy()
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
    vkDevice = VK_NULL_HANDLE;
}
