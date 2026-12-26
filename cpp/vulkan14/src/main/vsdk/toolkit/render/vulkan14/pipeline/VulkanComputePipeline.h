#ifndef __VULKAN_COMPUTE_PIPELINE__
#define __VULKAN_COMPUTE_PIPELINE__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/descriptorSets/VulkanDescriptorSetBindings.h"

class VulkanSpirvReader;

/**
A compute shader with its layout: storage buffers (and, for ray queries, an
acceleration structure) in one push descriptor set, one block of push
constants and 32 bit specialization constants.
*/
class VulkanComputePipeline {
  private:
    VkDevice vkDevice;
    VulkanDescriptorSetBindings bindings;
    java::ArrayList<VkSpecializationMapEntry> specializationEntries;
    java::ArrayList<uint32_t> specializationValues;
    VkDescriptorSetLayout descriptorSetLayout;
    VkPipelineLayout pipelineLayout;
    VkPipeline pipeline;
    uint32_t pushConstantSize;

  public:
    VulkanComputePipeline();
    ~VulkanComputePipeline();

    /** The bindings of the set, to be completed before `create` */
    VulkanDescriptorSetBindings &getBindings();
    /** Value of a `layout(constant_id = id)`, before `create` */
    void addSpecializationConstant(uint32_t id, uint32_t value);
    /**
    @param cache keeps the compiled code for equal pipelines, or VK_NULL_HANDLE
    @return false, with a message, when the shader cannot be used
    */
    bool create(VkDevice device, VkPipelineCache cache, const VulkanSpirvReader &reader,
        const java::String &shaderFile, uint32_t inPushConstantSize);
    /** @param buffers one for each binding, in their order */
    void cmdBind(VkCommandBuffer cmd, const java::ArrayList<VkDescriptorBufferInfo> &buffers) const;
    /**
    @param buffers one for each of the first bindings, in their order
    @param accelerationStructure for the binding that follows those of the
    buffers, of type VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR
    */
    void cmdBind(VkCommandBuffer cmd, const java::ArrayList<VkDescriptorBufferInfo> &buffers,
        VkAccelerationStructureKHR accelerationStructure) const;
    void cmdPushConstants(VkCommandBuffer cmd, const void *values) const;
    void destroy();
    /** `destroy`, and forgets the bindings and the constants */
    void reset();
};

#endif
