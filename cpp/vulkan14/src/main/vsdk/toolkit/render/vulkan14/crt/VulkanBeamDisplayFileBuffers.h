#ifndef __VULKAN_BEAM_DISPLAY_FILE_BUFFERS__
#define __VULKAN_BEAM_DISPLAY_FILE_BUFFERS__

#include <cstdint>

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"

class BeamDisplayFile;
class VulkanResourceAllocator;

/**
Device copies of the display files (instance rate vertex buffers of
`BeamSegment`), in host visible memory: a file is uploaded the first frame
it is drawn, with no queue wait, and its buffer is destroyed once it has not
been used for more frames than can be in flight.
*/
class VulkanBeamDisplayFileBuffers {
  private:
    class Entry {
      public:
        long fileId;
        VulkanBufferResource buffer;
        uint64_t lastUsedFrame;
    };

    /// BORROW: allocator of the renderer; must outlive this object; never
    /// deleted here.
    VulkanResourceAllocator *resourceAllocator;
    uint32_t framesInFlight;
    java::ArrayList<Entry> entries;

  public:
    VulkanBeamDisplayFileBuffers();

    /// BORROW: `allocatorRef`: kept by this object; must outlive it.
    void init(VulkanResourceAllocator *allocatorRef, uint32_t framesInFlight);
    /** @return the vertex buffer of the file, VK_NULL_HANDLE if it is empty */
    /// BORROW: `fileRef`: valid during the call; never deleted here.
    VkBuffer getBuffer(const BeamDisplayFile *fileRef, uint64_t frameNumber);
    /** Destroys the buffers not used since `frameNumber - framesInFlight` */
    void collect(uint64_t frameNumber);
    void destroy();
};

#endif
