#include <cstdio>

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanComputePipeline.h"
#include "vsdk/toolkit/render/vulkan14/shader/VulkanSpirvReader.h"

VulkanComputePipeline::VulkanComputePipeline()
    : vkDevice(VK_NULL_HANDLE), descriptorSetLayout(VK_NULL_HANDLE),
      pipelineLayout(VK_NULL_HANDLE), pipeline(VK_NULL_HANDLE), pushConstantSize(0)
{
}

VulkanComputePipeline::~VulkanComputePipeline()
{
    destroy();
}

VulkanDescriptorSetBindings &
VulkanComputePipeline::getBindings()
{
    return bindings;
}

void
VulkanComputePipeline::addSpecializationConstant(uint32_t id, uint32_t value)
{
    VkSpecializationMapEntry entry;
    entry.constantID = id;
    entry.offset = static_cast<uint32_t>(sizeof(uint32_t) * specializationValues.size());
    entry.size = sizeof(uint32_t);
    specializationEntries.add(entry);
    specializationValues.add(value);
}

bool
VulkanComputePipeline::create(VkDevice device, VkPipelineCache cache,
    const VulkanSpirvReader &reader, const java::String &shaderFile, uint32_t inPushConstantSize)
{
    vkDevice = device;
    pushConstantSize = inPushConstantSize;
    const VkShaderModule module = reader.createShaderModule(device, shaderFile);
    if (module == VK_NULL_HANDLE) {
        fprintf(stderr, "Cannot load %s\n", shaderFile.c_str());
        return false;
    }
    descriptorSetLayout = bindings.createPushLayout(device);

    VkPushConstantRange range;
    range.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    range.offset = 0;
    range.size = pushConstantSize;
    VkPipelineLayoutCreateInfo layoutInfo{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    layoutInfo.setLayoutCount = 1;
    layoutInfo.pSetLayouts = &descriptorSetLayout;
    layoutInfo.pushConstantRangeCount = pushConstantSize > 0 ? 1 : 0;
    layoutInfo.pPushConstantRanges = &range;
    VkResult result = vkCreatePipelineLayout(device, &layoutInfo, nullptr, &pipelineLayout);
    if (result == VK_SUCCESS) {
        VkSpecializationInfo specialization{};
        specialization.mapEntryCount = static_cast<uint32_t>(specializationEntries.size());
        specialization.pMapEntries = ArrayListStorage::data(specializationEntries);
        specialization.dataSize = sizeof(uint32_t) * specializationValues.size();
        specialization.pData = ArrayListStorage::data(specializationValues);
        VkComputePipelineCreateInfo info{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        info.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        info.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        info.stage.module = module;
        info.stage.pName = "main";
        info.stage.pSpecializationInfo = &specialization;
        info.layout = pipelineLayout;
        result = vkCreateComputePipelines(device, cache, 1, &info, nullptr, &pipeline);
    }
    vkDestroyShaderModule(device, module, nullptr);
    if (result != VK_SUCCESS) {
        fprintf(stderr, "Compute pipeline creation failed: %s\n", shaderFile.c_str());
        return false;
    }
    return true;
}

void
VulkanComputePipeline::cmdBind(
    VkCommandBuffer cmd, const java::ArrayList<VkDescriptorBufferInfo> &buffers) const
{
    java::ArrayList<VkWriteDescriptorSet> writes(buffers.size());
    for (long int i = 0; i < buffers.size(); i++) {
        writes.add(bindings.makeWrite(VK_NULL_HANDLE, bindings.data()[i].binding, &buffers.get(i)));
    }
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
    vkCmdPushDescriptorSet(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipelineLayout, 0,
        static_cast<uint32_t>(writes.size()), ArrayListStorage::data(writes));
}

void
VulkanComputePipeline::cmdBind(VkCommandBuffer cmd, const java::ArrayList<VkDescriptorBufferInfo> &buffers,
    VkAccelerationStructureKHR accelerationStructure) const
{
    java::ArrayList<VkWriteDescriptorSet> writes(buffers.size() + 1);
    for (long int i = 0; i < buffers.size(); i++) {
        writes.add(bindings.makeWrite(VK_NULL_HANDLE, bindings.data()[i].binding, &buffers.get(i)));
    }
    VkWriteDescriptorSetAccelerationStructureKHR structures{
        VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR};
    structures.accelerationStructureCount = 1;
    structures.pAccelerationStructures = &accelerationStructure;
    writes.add(bindings.makeWrite(VK_NULL_HANDLE, bindings.data()[buffers.size()].binding, &structures));
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
    vkCmdPushDescriptorSet(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipelineLayout, 0,
        static_cast<uint32_t>(writes.size()), ArrayListStorage::data(writes));
}

void
VulkanComputePipeline::cmdPushConstants(VkCommandBuffer cmd, const void *values) const
{
    vkCmdPushConstants(
        cmd, pipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, pushConstantSize, values);
}

void
VulkanComputePipeline::destroy()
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

void
VulkanComputePipeline::reset()
{
    destroy();
    bindings.clear();
    specializationEntries.clear();
    specializationValues.clear();
}
