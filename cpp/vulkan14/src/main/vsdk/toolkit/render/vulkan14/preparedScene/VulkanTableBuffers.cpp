#include "java/lang/Float.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanTableBuffers.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanTimedCommands.h"

VulkanTableBuffers::VulkanTableBuffers() : resourceAllocator(nullptr), buffers{}, hostNumbers()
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
        cmd, values.size() == 0 ? unused : values,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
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
VulkanTableBuffers::appendNumbers(
    VkCommandBuffer cmd, long int uploaded, VkBuffer source, long int count, bool isDoublePrecision)
{
    const VkDeviceSize numberBytes = isDoublePrecision ? sizeof(double) : sizeof(float);
    hostNumbers = buffers[0];
    buffers[0] = resourceAllocator->createBuffer(getArrayBytes(uploaded + count, numberBytes),
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    VulkanTimedCommands::cmdBarrier(cmd);
    VkBufferCopy region{};
    region.size = static_cast<VkDeviceSize>(uploaded) * numberBytes;
    if (uploaded > 0) {
        vkCmdCopyBuffer(cmd, hostNumbers.buffer, buffers[0].buffer, 1, &region);
    }
    region.dstOffset = region.size;
    region.size = static_cast<VkDeviceSize>(count) * numberBytes;
    if (count > 0) {
        vkCmdCopyBuffer(cmd, source, buffers[0].buffer, 1, &region);
    }
    VulkanTimedCommands::cmdBarrier(cmd);
}

void
VulkanTableBuffers::destroy()
{
    if (hostNumbers.buffer != VK_NULL_HANDLE) {
        resourceAllocator->destroy(hostNumbers);
        hostNumbers = VulkanBufferResource();
    }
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

VkDeviceSize
VulkanTableBuffers::getArrayBytes(long int rows, size_t rowBytes)
{
    const VkDeviceSize unit = 256;
    const VkDeviceSize bytes = static_cast<VkDeviceSize>(rows > 0 ? rows : 1) * rowBytes;
    return (bytes + unit - 1) / unit * unit;
}

VkDeviceSize
VulkanTableBuffers::getRequiredBytes(const java::ArrayList<double> &numbers,
    const java::ArrayList<int32_t> &integers, const java::ArrayList<uint32_t> &words,
    bool isDoublePrecision)
{
    return getArrayBytes(numbers.size(), isDoublePrecision ? sizeof(double) : sizeof(float)) +
        getArrayBytes(integers.size(), sizeof(int32_t)) + getArrayBytes(words.size(), sizeof(uint32_t));
}

void
VulkanTableBuffers::writeNumber(void *tableRef, long int index, double value, bool isDoublePrecision)
{
    if (isDoublePrecision) {
        static_cast<double *>(tableRef)[index] = value;
    }
    else {
        const double largest = static_cast<double>(java::Float::MAX_VALUE);
        static_cast<float *>(tableRef)[index] =
            static_cast<float>(value > largest ? largest : value < -largest ? -largest : value);
    }
}

double
VulkanTableBuffers::readNumber(const void *tableRef, long int index, bool isDoublePrecision)
{
    return isDoublePrecision ? static_cast<const double *>(tableRef)[index]
                             : static_cast<double>(static_cast<const float *>(tableRef)[index]);
}
