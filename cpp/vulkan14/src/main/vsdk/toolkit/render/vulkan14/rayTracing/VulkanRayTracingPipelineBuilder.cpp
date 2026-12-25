#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/vulkan14/common/VulkanUnsignedMath.h"
#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanRayTracingPipelineBuilder.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

VulkanRayTracingPipelineBuilder::VulkanRayTracingPipelineBuilder()
    : vkDevice(VK_NULL_HANDLE), requestedRecursionDepth(1),
      pipelineRecursionDepth(0)
{
}

VulkanRayTracingPipelineBuilder::~VulkanRayTracingPipelineBuilder()
{
    destroyShaderModules();
}

uint32_t
VulkanRayTracingPipelineBuilder::addStage(
    VkShaderStageFlagBits stage, VkShaderModule module, const char *entryPoint)
{
    VkPipelineShaderStageCreateInfo info{
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
    info.stage = stage;
    info.module = module;
    info.pName = entryPoint;
    stages.add(info);
    return static_cast<uint32_t>(stages.size() - 1);
}

VkRayTracingShaderGroupCreateInfoKHR
VulkanRayTracingPipelineBuilder::makeEmptyGroup(
    VkRayTracingShaderGroupTypeKHR type)
{
    VkRayTracingShaderGroupCreateInfoKHR group{
        VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR};
    group.type = type;
    group.generalShader = VK_SHADER_UNUSED_KHR;
    group.closestHitShader = VK_SHADER_UNUSED_KHR;
    group.anyHitShader = VK_SHADER_UNUSED_KHR;
    group.intersectionShader = VK_SHADER_UNUSED_KHR;
    return group;
}

uint32_t
VulkanRayTracingPipelineBuilder::addGeneralGroup(uint32_t stageIndex)
{
    VkRayTracingShaderGroupCreateInfoKHR group =
        makeEmptyGroup(VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR);
    group.generalShader = stageIndex;
    groups.add(group);
    return static_cast<uint32_t>(groups.size() - 1);
}

uint32_t
VulkanRayTracingPipelineBuilder::addTrianglesHitGroup(
    uint32_t closestHitStage, uint32_t anyHitStage)
{
    VkRayTracingShaderGroupCreateInfoKHR group =
        makeEmptyGroup(VK_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT_GROUP_KHR);
    group.closestHitShader = closestHitStage;
    group.anyHitShader = anyHitStage;
    groups.add(group);
    return static_cast<uint32_t>(groups.size() - 1);
}

uint32_t
VulkanRayTracingPipelineBuilder::addProceduralHitGroup(
    uint32_t intersectionStage, uint32_t closestHitStage, uint32_t anyHitStage)
{
    VkRayTracingShaderGroupCreateInfoKHR group = makeEmptyGroup(
        VK_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT_GROUP_KHR);
    group.intersectionShader = intersectionStage;
    group.closestHitShader = closestHitStage;
    group.anyHitShader = anyHitStage;
    groups.add(group);
    return static_cast<uint32_t>(groups.size() - 1);
}

void
VulkanRayTracingPipelineBuilder::addDescriptorSetLayout(
    VkDescriptorSetLayout layout)
{
    setLayouts.add(layout);
}

void
VulkanRayTracingPipelineBuilder::addPushConstantRange(
    VkShaderStageFlags stageFlags, uint32_t offset, uint32_t size)
{
    VkPushConstantRange range;
    range.stageFlags = stageFlags;
    range.offset = offset;
    range.size = size;
    pushConstantRanges.add(range);
}

void
VulkanRayTracingPipelineBuilder::setMaxRecursionDepth(uint32_t depth)
{
    requestedRecursionDepth = depth;
}

bool
VulkanRayTracingPipelineBuilder::createPipeline(VkDevice device,
    const VkPhysicalDeviceRayTracingPipelinePropertiesKHR &properties,
    VkPipeline *outPipeline, VkPipelineLayout *outLayout)
{
    vkDevice = device;
    *outPipeline = VK_NULL_HANDLE;
    *outLayout = VK_NULL_HANDLE;

    VkPipelineLayoutCreateInfo layoutInfo{
        VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    layoutInfo.setLayoutCount = static_cast<uint32_t>(setLayouts.size());
    layoutInfo.pSetLayouts = ArrayListStorage::data(setLayouts);
    layoutInfo.pushConstantRangeCount =
        static_cast<uint32_t>(pushConstantRanges.size());
    layoutInfo.pPushConstantRanges = ArrayListStorage::data(pushConstantRanges);
    if (vkCreatePipelineLayout(device, &layoutInfo, nullptr, outLayout) !=
        VK_SUCCESS) {
        return false;
    }

    pipelineRecursionDepth = VulkanUnsignedMath::max(1u,
        VulkanUnsignedMath::min(
            properties.maxRayRecursionDepth, requestedRecursionDepth));

    VkRayTracingPipelineCreateInfoKHR pipelineInfo{
        VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_CREATE_INFO_KHR};
    pipelineInfo.stageCount = static_cast<uint32_t>(stages.size());
    pipelineInfo.pStages = ArrayListStorage::data(stages);
    pipelineInfo.groupCount = static_cast<uint32_t>(groups.size());
    pipelineInfo.pGroups = ArrayListStorage::data(groups);
    pipelineInfo.maxPipelineRayRecursionDepth = pipelineRecursionDepth;
    pipelineInfo.layout = *outLayout;
    if (vkCreateRayTracingPipelinesKHR(device, VK_NULL_HANDLE, VK_NULL_HANDLE,
            1, &pipelineInfo, nullptr, outPipeline) != VK_SUCCESS) {
        vkDestroyPipelineLayout(device, *outLayout, nullptr);
        *outLayout = VK_NULL_HANDLE;
        return false;
    }
    return true;
}

void
VulkanRayTracingPipelineBuilder::destroyShaderModules()
{
    if (vkDevice != VK_NULL_HANDLE) {
        for (long int i = 0; i < stages.size(); i++) {
            vkDestroyShaderModule(vkDevice, stages.get(i).module, nullptr);
        }
    }
    stages.clear();
}

uint32_t
VulkanRayTracingPipelineBuilder::getGroupCount() const
{
    return static_cast<uint32_t>(groups.size());
}

uint32_t
VulkanRayTracingPipelineBuilder::getPipelineRecursionDepth() const
{
    return pipelineRecursionDepth;
}

VkPhysicalDeviceRayTracingPipelinePropertiesKHR
VulkanRayTracingPipelineBuilder::queryProperties(
    VkPhysicalDevice physicalDevice)
{
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR properties{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR};
    VkPhysicalDeviceProperties2 properties2{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties2.pNext = &properties;
    vkGetPhysicalDeviceProperties2(physicalDevice, &properties2);
    properties.pNext = nullptr;
    return properties;
}

void
VulkanRayTracingPipelineBuilder::setSpecialization(const VkSpecializationInfo *specialization)
{
    for (long int i = 0; i < stages.size(); i++) {
        VkPipelineShaderStageCreateInfo stage = stages.get(i);
        stage.pSpecializationInfo = specialization;
        stages.set(i, stage);
    }
}
