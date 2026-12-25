#ifndef __VULKAN_DESCRIPTOR_SET_BINDINGS__
#define __VULKAN_DESCRIPTOR_SET_BINDINGS__

#include <cstdio>
#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

class VulkanDescriptorSetBindings {
  public:
    static VkDescriptorSet
    allocateDescriptorSet(
        VkDevice device, VkDescriptorPool pool, VkDescriptorSetLayout layout)
    {
        VkResult result;
        VkDescriptorSetAllocateInfo allocInfo = {
            VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        allocInfo.descriptorPool = pool;
        allocInfo.descriptorSetCount = 1;
        allocInfo.pSetLayouts = &layout;

        VkDescriptorSet set;
        result = vkAllocateDescriptorSets(device, &allocInfo, &set);
        if (!(result == VK_SUCCESS)) {
            fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        }
        return set;
    }

    VulkanDescriptorSetBindings() = default;
    VulkanDescriptorSetBindings(const java::ArrayList<VkDescriptorSetLayoutBinding> &bindings)
    {
        setBindings(bindings);
    }

    void
    addBinding(uint32_t binding,

        VkDescriptorType type, uint32_t count, VkShaderStageFlags stageFlags,
        const VkSampler *pImmutableSampler = nullptr)
    {
        vectorVkDescriptorSetLayoutBinding.add(
            {binding, type, count, stageFlags, pImmutableSampler});
    }

    void
    addBinding(const VkDescriptorSetLayoutBinding &layoutBinding)
    {
        vectorVkDescriptorSetLayoutBinding.add(layoutBinding);
    }

    void
    setBindings(const java::ArrayList<VkDescriptorSetLayoutBinding> &bindings)
    {
        vectorVkDescriptorSetLayoutBinding.clear();
        for (long int i = 0; i < bindings.size(); i++) {
            vectorVkDescriptorSetLayoutBinding.add(bindings.get(i));
        }
    }

    void
    clear()
    {
        vectorVkDescriptorSetLayoutBinding.clear();
    }
    bool
    empty() const
    {
        return vectorVkDescriptorSetLayoutBinding.size() == 0;
    }
    size_t
    size() const
    {
        return vectorVkDescriptorSetLayoutBinding.size();
    }
    const VkDescriptorSetLayoutBinding *
    data() const
    {
        return ArrayListStorage::data(vectorVkDescriptorSetLayoutBinding);
    }

    VkDescriptorSetLayout createLayout(
        VkDevice device, VkDescriptorSetLayoutCreateFlags flags = 0);

    /**
    Layout of a set written with `vkCmdPushDescriptorSet` (core and required
    in Vulkan 1.4): no pool, no `VkDescriptorSet`, and the descriptors are
    recorded in the command buffer, so changing them (for example after a
    resize) never touches a set that a frame in flight may still use. Build
    the writes with `makeWrite(VK_NULL_HANDLE, ...)`; the set must not have
    more than `maxPushDescriptors` descriptors (at least 32).
    */
    VkDescriptorSetLayout
    createPushLayout(VkDevice device)
    {
        return createLayout(
            device, VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT);
    }

    VkDescriptorPool createPool(VkDevice device, uint32_t maxSets = 1,
        VkDescriptorPoolCreateFlags flags = 0) const;

    void addRequiredPoolSizes(
        java::ArrayList<VkDescriptorPoolSize> &poolSizes, uint32_t numSets) const;

    VkWriteDescriptorSet makeWrite(VkDescriptorSet dstSet, uint32_t dstBinding,
        uint32_t arrayElement = 0) const;
    VkWriteDescriptorSet makeWrite(VkDescriptorSet dstSet, uint32_t dstBinding,
        const VkDescriptorImageInfo *pImageInfo,
        uint32_t arrayElement = 0) const;
    VkWriteDescriptorSet makeWrite(VkDescriptorSet dstSet, uint32_t dstBinding,
        const VkDescriptorBufferInfo *pBufferInfo,
        uint32_t arrayElement = 0) const;
    VkWriteDescriptorSet makeWrite(VkDescriptorSet dstSet, uint32_t dstBinding,
        const VkWriteDescriptorSetAccelerationStructureKHR *pAccel,
        uint32_t arrayElement = 0) const;
    VkWriteDescriptorSet makeWriteArray(VkDescriptorSet dstSet,
        uint32_t dstBinding, const VkDescriptorImageInfo *pImageInfo) const;

  protected:
    java::ArrayList<VkDescriptorSetLayoutBinding> vectorVkDescriptorSetLayoutBinding;
};

#endif
