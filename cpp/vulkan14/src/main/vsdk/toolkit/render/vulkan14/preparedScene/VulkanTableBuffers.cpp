#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanTableBuffers.h"

VulkanTableBuffers::VulkanTableBuffers() : resourceAllocator(nullptr), buffers{}
{
}

void
VulkanTableBuffers::init(VulkanResourceAllocator *allocator)
{
    resourceAllocator = allocator;
}

template <class T>
void
VulkanTableBuffers::upload(VkCommandBuffer cmd, uint32_t binding, const java::ArrayList<T> &values)
{
    // A descriptor cannot be empty: a table without values has an unused one
    java::ArrayList<T> unused;
    if (values.size() == 0) {
        unused.add(T());
    }
    buffers[binding] = resourceAllocator->createBuffer(
        cmd, values.size() == 0 ? unused : values, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
}

void
VulkanTableBuffers::upload(VkCommandBuffer cmd, const java::ArrayList<double> &numbers,
    const java::ArrayList<int32_t> &integers, const java::ArrayList<uint32_t> &words,
    bool isDoublePrecision)
{
    destroy();
    if (isDoublePrecision) {
        upload(cmd, 0, numbers);
    }
    else {
        java::ArrayList<float> singles(numbers.size());
        for (long int i = 0; i < numbers.size(); i++) {
            singles.add(static_cast<float>(numbers.get(i)));
        }
        upload(cmd, 0, singles);
    }
    upload(cmd, 1, integers);
    upload(cmd, 2, words);
}

void
VulkanTableBuffers::destroy()
{
    for (uint32_t i = 0; i < BINDING_COUNT; i++) {
        if (buffers[i].buffer != VK_NULL_HANDLE) {
            resourceAllocator->destroy(buffers[i]);
            buffers[i] = VulkanBufferResource();
        }
    }
}

VkDescriptorBufferInfo
VulkanTableBuffers::getDescriptor(uint32_t binding) const
{
    VkDescriptorBufferInfo info;
    info.buffer = buffers[binding].buffer;
    info.offset = 0;
    info.range = VK_WHOLE_SIZE;
    return info;
}
