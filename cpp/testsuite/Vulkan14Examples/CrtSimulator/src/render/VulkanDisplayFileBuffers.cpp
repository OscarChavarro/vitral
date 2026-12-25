#include <cstring>

#include "java/util/ArrayList.txx"

#include "model/DisplayFile.h"
#include "render/VulkanDisplayFileBuffers.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

VulkanDisplayFileBuffers::VulkanDisplayFileBuffers()
    : resourceAllocator(nullptr), framesInFlight(3)
{
}

void
VulkanDisplayFileBuffers::init(
    VulkanResourceAllocator *allocator, uint32_t inFramesInFlight)
{
    resourceAllocator = allocator;
    framesInFlight = inFramesInFlight;
}

VkBuffer
VulkanDisplayFileBuffers::getBuffer(const DisplayFile *file, uint64_t frameNumber)
{
    if (file == nullptr || file->getSegments().size() == 0) {
        return VK_NULL_HANDLE;
    }
    for (long int i = 0; i < entries.size(); i++) {
        if (entries.get(i).fileId == file->getId()) {
            entries.get(i).lastUsedFrame = frameNumber;
            return entries.get(i).buffer.buffer;
        }
    }
    const java::ArrayList<BeamSegment> &segments = file->getSegments();
    const VkDeviceSize size =
        static_cast<VkDeviceSize>(sizeof(BeamSegment) * segments.size());
    Entry entry;
    entry.fileId = file->getId();
    entry.lastUsedFrame = frameNumber;
    entry.buffer = resourceAllocator->createBuffer(size,
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    void *mapped = resourceAllocator->map(entry.buffer);
    memcpy(mapped, ArrayListStorage::data(segments), static_cast<size_t>(size));
    resourceAllocator->unmap(entry.buffer);
    entries.add(entry);
    return entry.buffer.buffer;
}

void
VulkanDisplayFileBuffers::collect(uint64_t frameNumber)
{
    for (long int i = entries.size() - 1; i >= 0; i--) {
        if (entries.get(i).lastUsedFrame + framesInFlight + 1 < frameNumber) {
            resourceAllocator->destroy(entries.get(i).buffer);
            entries.remove(i);
        }
    }
}

void
VulkanDisplayFileBuffers::destroy()
{
    for (long int i = 0; i < entries.size(); i++) {
        resourceAllocator->destroy(entries.get(i).buffer);
    }
    entries.clear();
}
