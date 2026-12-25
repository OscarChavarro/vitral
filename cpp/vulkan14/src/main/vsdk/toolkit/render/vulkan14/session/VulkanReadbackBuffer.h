#ifndef __VULKAN_READBACK_BUFFER__
#define __VULKAN_READBACK_BUFFER__

#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"

class VulkanResourceAllocator;

/** A storage buffer that a shader writes and the host reads, such as an image
that is not presented */
class VulkanReadbackBuffer {
  private:
    VulkanResourceAllocator *resourceAllocator;
    VulkanBufferResource buffer;
    VkDeviceSize sizeInBytes;

  public:
    VulkanReadbackBuffer();

    void init(VulkanResourceAllocator *allocator);
    /** Its contents are lost when the size changes */
    void resize(VkDeviceSize size);
    void destroy();

    VkDescriptorBufferInfo getDescriptor() const;
    /** @return the contents, until `unmap`, or null */
    const void *map();
    void unmap();
};

#endif
