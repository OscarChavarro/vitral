#include <cstring>

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/media/crt/BeamDisplayFile.h"
#include "vsdk/toolkit/render/vulkan14/crt/VulkanBeamDisplayFileBuffers.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"

VulkanBeamDisplayFileBuffers::VulkanBeamDisplayFileBuffers()
    : resourceAllocator(nullptr), framesInFlight(3)
{
}

void
VulkanBeamDisplayFileBuffers::init(
    VulkanResourceAllocator *allocatorRef, uint32_t inFramesInFlight)
{
    resourceAllocator = allocatorRef;
    framesInFlight = inFramesInFlight;
}

VkBuffer
VulkanBeamDisplayFileBuffers::getBuffer(const BeamDisplayFile *fileRef, uint64_t frameNumber)
{
    if (fileRef == nullptr || fileRef->getSegments().size() == 0) {
        return VK_NULL_HANDLE;
    }
    for (long int i = 0; i < entries.size(); i++) {
        if (entries.get(i).fileId == fileRef->getId()) {
            entries.get(i).lastUsedFrame = frameNumber;
            return entries.get(i).buffer.buffer;
        }
    }
    const java::ArrayList<BeamSegment> &segments = fileRef->getSegments();
    const VkDeviceSize size =
        static_cast<VkDeviceSize>(sizeof(BeamSegment) * segments.size());
    Entry entry;
    entry.fileId = fileRef->getId();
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
VulkanBeamDisplayFileBuffers::collect(uint64_t frameNumber)
{
    for (long int i = entries.size() - 1; i >= 0; i--) {
        if (entries.get(i).lastUsedFrame + framesInFlight + 1 < frameNumber) {
            resourceAllocator->destroy(entries.get(i).buffer);
            entries.remove(i);
        }
    }
}

void
VulkanBeamDisplayFileBuffers::destroy()
{
    for (long int i = 0; i < entries.size(); i++) {
        resourceAllocator->destroy(entries.get(i).buffer);
    }
    entries.clear();
}
