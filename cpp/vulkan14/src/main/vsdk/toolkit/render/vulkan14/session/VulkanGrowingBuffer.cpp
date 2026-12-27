#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanTableBuffers.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanGrowingBuffer.h"

VulkanGrowingBuffer::VulkanGrowingBuffer()
    : sessionRef(nullptr), nameRef(""), place(DEVICE), buffer(), capacity(0), memory(nullptr)
{
}

VulkanGrowingBuffer::~VulkanGrowingBuffer()
{
    destroy();
}

void
VulkanGrowingBuffer::init(VulkanSession *inSessionRef, Place inPlace, const char *inNameRef)
{
    sessionRef = inSessionRef;
    place = inPlace;
    nameRef = inNameRef;
}

void
VulkanGrowingBuffer::release(VulkanBufferResource &released)
{
    if (memory != nullptr) {
        sessionRef->getAllocator()->unmap(released);
        memory = nullptr;
    }
    sessionRef->getAllocator()->destroy(released);
}

void
VulkanGrowingBuffer::destroy()
{
    if (capacity > 0) {
        release(buffer);
        capacity = 0;
    }
}

void
VulkanGrowingBuffer::reserve(VkDeviceSize bytes, VkDeviceSize keptBytes)
{
    if (bytes <= capacity && capacity > 0) {
        return;
    }
    const VkDeviceSize limit = sessionRef->getDeviceInfo().properties10.limits.maxStorageBufferRange / 256 * 256;
    const VkDeviceSize wished = VulkanTableBuffers::getArrayBytes(static_cast<long int>(bytes + bytes / 4), 1);
    VkDeviceSize larger = wished < limit ? wished : limit;
    if (bytes > limit) {
        Logger::reportMessage("VulkanGrowingBuffer", Logger::FATAL_ERROR, "",
            java::String(nameRef) + " do not fit in a buffer of the device: they need " +
                VulkanDeviceMemoryUsage::toMegabytes(bytes) + " of " + VulkanDeviceMemoryUsage::toMegabytes(limit));
        return;
    }
    if (keptBytes == 0) {
        destroy();
    }
    if (place == DEVICE && !sessionRef->hasMemoryFor(larger)) {
        // Without room to grow
        larger = VulkanTableBuffers::getArrayBytes(static_cast<long int>(bytes), 1);
    }
    if (place == DEVICE && !sessionRef->hasMemoryFor(larger)) {
        Logger::reportMessage("VulkanGrowingBuffer", Logger::FATAL_ERROR, "",
            java::String(nameRef) + " do not fit in the device: " + sessionRef->getProblem());
        return;
    }
    VkMemoryPropertyFlags properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    if (place != DEVICE) {
        properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT |
            (place == HOST_FOR_READING ? VK_MEMORY_PROPERTY_HOST_CACHED_BIT : 0);
    }
    VulkanBufferResource created = sessionRef->getAllocator()->createBuffer(
        larger, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, properties);
    if (keptBytes > 0) {
        VkCommandBuffer cmd = sessionRef->getCommandPool().createCommandBuffer();
        VkBufferCopy region{};
        region.size = keptBytes;
        vkCmdCopyBuffer(cmd, buffer.buffer, created.buffer, 1, &region);
        sessionRef->submitAndWait(cmd);
        release(buffer);
    }
    buffer = created;
    capacity = larger;
    if (place != DEVICE) {
        memory = sessionRef->getAllocator()->map(buffer);
    }
}

VkBuffer
VulkanGrowingBuffer::getBuffer() const
{
    return buffer.buffer;
}

VkDescriptorBufferInfo
VulkanGrowingBuffer::getDescriptor() const
{
    VkDescriptorBufferInfo info;
    info.buffer = buffer.buffer;
    info.offset = 0;
    info.range = VK_WHOLE_SIZE;
    return info;
}

void *
VulkanGrowingBuffer::getMemory() const
{
    return memory;
}
