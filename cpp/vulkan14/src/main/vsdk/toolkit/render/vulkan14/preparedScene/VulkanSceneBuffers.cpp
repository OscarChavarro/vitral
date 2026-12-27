#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/render/vulkan14/descriptorSets/VulkanDescriptorSetBindings.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanSceneBuffers.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanTableBuffers.h"

VulkanSceneBuffers::VulkanSceneBuffers()
    : resourceAllocator(nullptr), buffers{}, descriptors{}, sizeInBytes(0)
{
}

void
VulkanSceneBuffers::init(VulkanResourceAllocator *allocator)
{
    resourceAllocator = allocator;
}

template <class T>
void
VulkanSceneBuffers::upload(VkCommandBuffer cmd, uint32_t binding, const java::ArrayList<T> &values)
{
    // A descriptor cannot be empty: a table without rows has an unused one
    java::ArrayList<T> unused;
    if (values.size() == 0) {
        unused.add(T());
    }
    const java::ArrayList<T> &rows = values.size() == 0 ? unused : values;
    buffers[binding] = resourceAllocator->createBuffer(cmd, rows,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    descriptors[binding].buffer = buffers[binding].buffer;
    descriptors[binding].offset = 0;
    descriptors[binding].range = sizeof(T) * rows.size();
    sizeInBytes += descriptors[binding].range;
}

void
VulkanSceneBuffers::upload(
    VkCommandBuffer cmd, const VulkanGeometryTables &tables, bool isDoublePrecision)
{
    destroy();
    if (isDoublePrecision) {
        upload(cmd, 0, tables.getNumbers());
    }
    else {
        const java::ArrayList<double> &numbers = tables.getNumbers();
        java::ArrayList<float> singles(numbers.size());
        for (long int i = 0; i < numbers.size(); i++) {
            singles.add(static_cast<float>(numbers.get(i)));
        }
        upload(cmd, 0, singles);
    }
    upload(cmd, 1, tables.getIntegers());
    upload(cmd, 2, tables.getGeometries());
    upload(cmd, 3, tables.getNodes());
    upload(cmd, 4, tables.getBodies());
}

void
VulkanSceneBuffers::destroy()
{
    for (uint32_t i = 0; i < BINDING_COUNT; i++) {
        if (buffers[i].buffer != VK_NULL_HANDLE) {
            resourceAllocator->destroy(buffers[i]);
            buffers[i] = VulkanBufferResource();
        }
    }
    sizeInBytes = 0;
}

void
VulkanSceneBuffers::addBindings(VulkanDescriptorSetBindings &bindings, VkShaderStageFlags stages)
{
    for (uint32_t i = 0; i < BINDING_COUNT; i++) {
        bindings.addBinding(i, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, stages);
    }
}

const VkDescriptorBufferInfo &
VulkanSceneBuffers::getDescriptor(uint32_t binding) const
{
    return descriptors[binding];
}

VkDeviceSize
VulkanSceneBuffers::getSizeInBytes() const
{
    return sizeInBytes;
}

VkDeviceSize
VulkanSceneBuffers::getRequiredBytes(const VulkanGeometryTables &tables, bool isDoublePrecision)
{
    return VulkanTableBuffers::getArrayBytes(
               tables.getNumbers().size(), isDoublePrecision ? sizeof(double) : sizeof(float)) +
        VulkanTableBuffers::getArrayBytes(tables.getIntegers().size(), sizeof(tables.getIntegers().get(0))) +
        VulkanTableBuffers::getArrayBytes(tables.getGeometries().size(), sizeof(tables.getGeometries().get(0))) +
        VulkanTableBuffers::getArrayBytes(tables.getNodes().size(), sizeof(tables.getNodes().get(0))) +
        VulkanTableBuffers::getArrayBytes(tables.getBodies().size(), sizeof(tables.getBodies().get(0)));
}
