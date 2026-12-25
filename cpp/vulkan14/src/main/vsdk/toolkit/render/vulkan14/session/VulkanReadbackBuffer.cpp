#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanReadbackBuffer.h"

VulkanReadbackBuffer::VulkanReadbackBuffer() : resourceAllocator(nullptr), sizeInBytes(0)
{
}

void
VulkanReadbackBuffer::init(VulkanResourceAllocator *allocator)
{
    resourceAllocator = allocator;
}

void
VulkanReadbackBuffer::resize(VkDeviceSize size)
{
    if (buffer.buffer != VK_NULL_HANDLE && sizeInBytes == size) {
        return;
    }
    destroy();
    buffer = resourceAllocator->createBuffer(size, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT |
            VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
    sizeInBytes = size;
}

void
VulkanReadbackBuffer::destroy()
{
    if (buffer.buffer != VK_NULL_HANDLE) {
        resourceAllocator->destroy(buffer);
        buffer = VulkanBufferResource();
    }
    sizeInBytes = 0;
}

VkDescriptorBufferInfo
VulkanReadbackBuffer::getDescriptor() const
{
    VkDescriptorBufferInfo info;
    info.buffer = buffer.buffer;
    info.offset = 0;
    info.range = VK_WHOLE_SIZE;
    return info;
}

const void *
VulkanReadbackBuffer::map()
{
    return resourceAllocator->map(buffer);
}

void
VulkanReadbackBuffer::unmap()
{
    resourceAllocator->unmap(buffer);
}
