
#include "vsdk/toolkit/render/vulkan14/descriptorSets/VulkanDescriptorSetBindings.h"
#include <cstdio>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

VkDescriptorSetLayout
VulkanDescriptorSetBindings::createLayout(
    VkDevice device, VkDescriptorSetLayoutCreateFlags flags)
{
    VkResult result;

    VkDescriptorSetLayoutCreateInfo createInfo = {
        VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    createInfo.bindingCount = uint32_t(vectorVkDescriptorSetLayoutBinding.size());
    createInfo.pBindings = ArrayListStorage::data(vectorVkDescriptorSetLayoutBinding);
    createInfo.flags = flags;
    createInfo.pNext = nullptr;

    VkDescriptorSetLayout descriptorSetLayout;
    result = vkCreateDescriptorSetLayout(
        device, &createInfo, nullptr, &descriptorSetLayout);
    if (!(result == VK_SUCCESS)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    return descriptorSetLayout;
}

void
VulkanDescriptorSetBindings::addRequiredPoolSizes(
    java::ArrayList<VkDescriptorPoolSize> &poolSizes, uint32_t numSets) const
{
    for (long int i = 0; i < vectorVkDescriptorSetLayoutBinding.size(); i++) {
        const auto m_binding = vectorVkDescriptorSetLayoutBinding.get(i);

        if (m_binding.descriptorCount == 0) {
            continue;
        }

        bool found = false;
        for (long int j = 0; j < poolSizes.size(); j++) {
            auto &poolSize = poolSizes.get(j);
            if (poolSize.type == m_binding.descriptorType) {
                poolSize.descriptorCount += m_binding.descriptorCount * numSets;
                found = true;
                break;
            }
        }
        if (!found) {
            VkDescriptorPoolSize poolSize{};
            poolSize.type = m_binding.descriptorType;
            poolSize.descriptorCount = m_binding.descriptorCount * numSets;
            poolSizes.add(poolSize);
        }
    }
}

VkDescriptorPool
VulkanDescriptorSetBindings::createPool(
    VkDevice device, uint32_t maxSets, VkDescriptorPoolCreateFlags flags) const
{
    VkResult result;

    java::ArrayList<VkDescriptorPoolSize> poolSizes;
    addRequiredPoolSizes(poolSizes, maxSets);

    VkDescriptorPool descrPool;
    VkDescriptorPoolCreateInfo descrPoolInfo = {};
    descrPoolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    descrPoolInfo.pNext = nullptr;
    descrPoolInfo.maxSets = maxSets;
    descrPoolInfo.poolSizeCount = uint32_t(poolSizes.size());
    descrPoolInfo.pPoolSizes = ArrayListStorage::data(poolSizes);
    descrPoolInfo.flags = flags;

    result =
        vkCreateDescriptorPool(device, &descrPoolInfo, nullptr, &descrPool);
    if (!(result == VK_SUCCESS)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    return descrPool;
}

VkWriteDescriptorSet
VulkanDescriptorSetBindings::makeWrite(
    VkDescriptorSet dstSet, uint32_t dstBinding, uint32_t arrayElement) const
{
    VkWriteDescriptorSet writeSet = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    writeSet.descriptorType = VK_DESCRIPTOR_TYPE_MAX_ENUM;
    for (long int i = 0; i < vectorVkDescriptorSetLayoutBinding.size(); i++) {
        const auto m_binding = vectorVkDescriptorSetLayoutBinding.get(i);
        if (m_binding.binding == dstBinding) {
            writeSet.descriptorCount = 1;
            writeSet.descriptorType = m_binding.descriptorType;
            writeSet.dstBinding = dstBinding;
            writeSet.dstSet = dstSet;
            writeSet.dstArrayElement = arrayElement;
            return writeSet;
        }
    }
    if (!(false && "binding not found")) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    return writeSet;
}

VkWriteDescriptorSet
VulkanDescriptorSetBindings::makeWrite(VkDescriptorSet dstSet, uint32_t dstBinding,
    const VkDescriptorImageInfo *pImageInfo, uint32_t arrayElement) const
{
    VkWriteDescriptorSet writeSet = makeWrite(dstSet, dstBinding, arrayElement);
    if (!(writeSet.descriptorType == VK_DESCRIPTOR_TYPE_SAMPLER ||
            writeSet.descriptorType ==
                VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER ||
            writeSet.descriptorType == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE ||
            writeSet.descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE ||
            writeSet.descriptorType == VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    writeSet.pImageInfo = pImageInfo;
    return writeSet;
}

VkWriteDescriptorSet
VulkanDescriptorSetBindings::makeWrite(VkDescriptorSet dstSet, uint32_t dstBinding,
    const VkDescriptorBufferInfo *pBufferInfo, uint32_t arrayElement) const
{
    VkWriteDescriptorSet writeSet = makeWrite(dstSet, dstBinding, arrayElement);
    if (!(writeSet.descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER ||
            writeSet.descriptorType ==
                VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC ||
            writeSet.descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER ||
            writeSet.descriptorType ==
                VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    writeSet.pBufferInfo = pBufferInfo;
    return writeSet;
}

VkWriteDescriptorSet
VulkanDescriptorSetBindings::makeWrite(VkDescriptorSet dstSet, uint32_t dstBinding,
    const VkWriteDescriptorSetAccelerationStructureKHR *pAccel,
    uint32_t arrayElement) const
{
    VkWriteDescriptorSet writeSet = makeWrite(dstSet, dstBinding, arrayElement);
    if (!(writeSet.descriptorType ==
            VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    writeSet.pNext = pAccel;
    return writeSet;
}

VkWriteDescriptorSet
VulkanDescriptorSetBindings::makeWriteArray(VkDescriptorSet dstSet,
    uint32_t dstBinding, const VkDescriptorImageInfo *pImageInfo) const
{
    VkWriteDescriptorSet writeSet = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    writeSet.descriptorType = VK_DESCRIPTOR_TYPE_MAX_ENUM;
    for (long int i = 0; i < vectorVkDescriptorSetLayoutBinding.size(); i++) {
        const auto m_binding = vectorVkDescriptorSetLayoutBinding.get(i);
        if (m_binding.binding == dstBinding) {
            writeSet.descriptorCount = m_binding.descriptorCount;
            writeSet.descriptorType = m_binding.descriptorType;
            writeSet.dstBinding = dstBinding;
            writeSet.dstSet = dstSet;
            writeSet.dstArrayElement = 0;
            break;
        }
    }
    if (!(writeSet.descriptorType != VK_DESCRIPTOR_TYPE_MAX_ENUM)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    if (!(writeSet.descriptorType == VK_DESCRIPTOR_TYPE_SAMPLER ||
            writeSet.descriptorType ==
                VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER ||
            writeSet.descriptorType == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE ||
            writeSet.descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE ||
            writeSet.descriptorType == VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    writeSet.pImageInfo = pImageInfo;
    if (!(writeSet.descriptorCount > 0)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    return writeSet;
}
