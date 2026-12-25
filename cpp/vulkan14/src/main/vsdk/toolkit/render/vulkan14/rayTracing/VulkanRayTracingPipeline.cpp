#include <cstdio>

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanRayTracingPipeline.h"
#include "vsdk/toolkit/render/vulkan14/shader/VulkanSpirvReader.h"

const VkShaderStageFlags VulkanRayTracingPipeline::STAGES;

VulkanRayTracingPipeline::VulkanRayTracingPipeline()
    : vkDevice(VK_NULL_HANDLE), descriptorSetLayout(VK_NULL_HANDLE),
      pipelineLayout(VK_NULL_HANDLE), pipeline(VK_NULL_HANDLE), pushConstantSize(0), missCount(0),
      hitCount(0), shadersLoaded(true)
{
}

VulkanRayTracingPipeline::~VulkanRayTracingPipeline()
{
    destroy();
}

VulkanDescriptorSetBindings &
VulkanRayTracingPipeline::getBindings()
{
    return bindings;
}

void
VulkanRayTracingPipeline::addSpecializationConstant(uint32_t id, uint32_t value)
{
    VkSpecializationMapEntry entry;
    entry.constantID = id;
    entry.offset = static_cast<uint32_t>(sizeof(uint32_t) * specializationValues.size());
    entry.size = sizeof(uint32_t);
    specializationEntries.add(entry);
    specializationValues.add(value);
}

uint32_t
VulkanRayTracingPipeline::loadStage(
    const VulkanSpirvReader &reader, VkShaderStageFlagBits stage, const java::String &file)
{
    if (file.isEmpty()) {
        return VK_SHADER_UNUSED_KHR;
    }
    const VkShaderModule module = reader.createShaderModule(vkDevice, file);
    if (module == VK_NULL_HANDLE) {
        fprintf(stderr, "Cannot load %s\n", file.c_str());
        shadersLoaded = false;
    }
    return builder.addStage(stage, module);
}

void
VulkanRayTracingPipeline::setRayGeneration(
    VkDevice device, const VulkanSpirvReader &reader, const java::String &file)
{
    vkDevice = device;
    builder.addGeneralGroup(loadStage(reader, VK_SHADER_STAGE_RAYGEN_BIT_KHR, file));
}

void
VulkanRayTracingPipeline::addMiss(const VulkanSpirvReader &reader, const java::String &file)
{
    builder.addGeneralGroup(loadStage(reader, VK_SHADER_STAGE_MISS_BIT_KHR, file));
    missCount++;
}

void
VulkanRayTracingPipeline::addHitGroup(const VulkanSpirvReader &reader,
    const java::String &intersection, const java::String &closestHit, const java::String &anyHit)
{
    const uint32_t intersectionStage =
        loadStage(reader, VK_SHADER_STAGE_INTERSECTION_BIT_KHR, intersection);
    const uint32_t closestStage =
        loadStage(reader, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, closestHit);
    const uint32_t anyStage = loadStage(reader, VK_SHADER_STAGE_ANY_HIT_BIT_KHR, anyHit);
    if (intersection.isEmpty()) {
        builder.addTrianglesHitGroup(closestStage, anyStage);
    }
    else {
        builder.addProceduralHitGroup(intersectionStage, closestStage, anyStage);
    }
    hitCount++;
}

bool
VulkanRayTracingPipeline::create(
    VkPhysicalDevice physicalDevice, VulkanResourceAllocator *allocator, uint32_t inPushConstantSize)
{
    pushConstantSize = inPushConstantSize;
    bool created = false;
    if (shadersLoaded) {
        descriptorSetLayout = bindings.createPushLayout(vkDevice);
        builder.addDescriptorSetLayout(descriptorSetLayout);
        if (pushConstantSize > 0) {
            builder.addPushConstantRange(STAGES, 0, pushConstantSize);
        }
        VkSpecializationInfo specialization{};
        specialization.mapEntryCount = static_cast<uint32_t>(specializationEntries.size());
        specialization.pMapEntries = ArrayListStorage::data(specializationEntries);
        specialization.dataSize = sizeof(uint32_t) * specializationValues.size();
        specialization.pData = ArrayListStorage::data(specializationValues);
        builder.setSpecialization(&specialization);
        const VkPhysicalDeviceRayTracingPipelinePropertiesKHR properties =
            VulkanRayTracingPipelineBuilder::queryProperties(physicalDevice);
        created = builder.createPipeline(vkDevice, properties, &pipeline, &pipelineLayout) &&
            shaderBindingTable.create(
                vkDevice, allocator, pipeline, properties, missCount, hitCount);
    }
    builder.destroyShaderModules();
    if (!created) {
        fprintf(stderr, "Ray tracing pipeline creation failed\n");
    }
    return created;
}

void
VulkanRayTracingPipeline::cmdBind(VkCommandBuffer cmd,
    const java::ArrayList<VkDescriptorBufferInfo> &buffers,
    VkAccelerationStructureKHR accelerationStructure) const
{
    java::ArrayList<VkWriteDescriptorSet> writes(buffers.size() + 1);
    for (long int i = 0; i < buffers.size(); i++) {
        writes.add(bindings.makeWrite(VK_NULL_HANDLE, bindings.data()[i].binding, &buffers.get(i)));
    }
    VkWriteDescriptorSetAccelerationStructureKHR structure{
        VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR};
    structure.accelerationStructureCount = 1;
    structure.pAccelerationStructures = &accelerationStructure;
    writes.add(bindings.makeWrite(
        VK_NULL_HANDLE, bindings.data()[buffers.size()].binding, &structure));
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipeline);
    vkCmdPushDescriptorSet(cmd, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipelineLayout, 0,
        static_cast<uint32_t>(writes.size()), ArrayListStorage::data(writes));
}

void
VulkanRayTracingPipeline::cmdPushConstants(VkCommandBuffer cmd, const void *values) const
{
    vkCmdPushConstants(cmd, pipelineLayout, STAGES, 0, pushConstantSize, values);
}

void
VulkanRayTracingPipeline::cmdTraceRays(VkCommandBuffer cmd, uint32_t width, uint32_t height) const
{
    shaderBindingTable.cmdTraceRays(cmd, width, height);
}

void
VulkanRayTracingPipeline::destroy()
{
    if (vkDevice == VK_NULL_HANDLE) {
        return;
    }
    shaderBindingTable.destroy();
    vkDestroyPipeline(vkDevice, pipeline, nullptr);
    vkDestroyPipelineLayout(vkDevice, pipelineLayout, nullptr);
    vkDestroyDescriptorSetLayout(vkDevice, descriptorSetLayout, nullptr);
    pipeline = VK_NULL_HANDLE;
    pipelineLayout = VK_NULL_HANDLE;
    descriptorSetLayout = VK_NULL_HANDLE;
    vkDevice = VK_NULL_HANDLE;
}

void
VulkanRayTracingPipeline::reset()
{
    destroy();
    bindings.clear();
    builder = VulkanRayTracingPipelineBuilder();
    specializationEntries.clear();
    specializationValues.clear();
    missCount = 0;
    hitCount = 0;
    shadersLoaded = true;
}
