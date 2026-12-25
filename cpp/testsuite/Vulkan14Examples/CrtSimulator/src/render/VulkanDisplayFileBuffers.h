#ifndef __VULKAN_DISPLAY_FILE_BUFFERS__
#define __VULKAN_DISPLAY_FILE_BUFFERS__

#include <cstdint>

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"

class DisplayFile;
class VulkanResourceAllocator;

/**
Device copies of the display files (instance rate vertex buffers of
`BeamSegment`), in host visible memory: a file is uploaded the first frame
it is drawn, with no queue wait, and its buffer is destroyed once it has not
been used for more frames than can be in flight.
*/
class VulkanDisplayFileBuffers {
  public:
    VulkanDisplayFileBuffers();

    void init(VulkanResourceAllocator *allocator, uint32_t framesInFlight);
    /** @return the vertex buffer of `file`, VK_NULL_HANDLE if it is empty */
    VkBuffer getBuffer(const DisplayFile *file, uint64_t frameNumber);
    /** Destroys the buffers not used since `frameNumber - framesInFlight` */
    void collect(uint64_t frameNumber);
    void destroy();

  private:
    class Entry {
      public:
        long fileId;
        VulkanBufferResource buffer;
        uint64_t lastUsedFrame;
    };

    VulkanResourceAllocator *resourceAllocator;
    uint32_t framesInFlight;
    java::ArrayList<Entry> entries;
};

#endif
