#ifndef __VULKAN_DEVICE_MEMORY_USAGE__
#define __VULKAN_DEVICE_MEMORY_USAGE__

#include "java/lang/String.h"
#include <vulkan/vulkan_core.h>

/**
The memory of the device (heaps with VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) that an
allocator holds, now and at most. Requested bytes are those of the buffers and
images; committed bytes are those of the blocks taken from the driver, which
hold them and are never smaller. What the driver and other processes use is
not counted, nor is the memory of the host.
*/
class VulkanDeviceMemoryUsage {
  private:
    VkDeviceSize requestedBytes;
    VkDeviceSize peakRequestedBytes;
    VkDeviceSize committedBytes;
    VkDeviceSize peakCommittedBytes;
    VkDeviceSize downgradedBytes;

  public:
    VulkanDeviceMemoryUsage();

    void addRequested(VkDeviceSize bytes);
    void removeRequested(VkDeviceSize bytes);
    void addCommitted(VkDeviceSize bytes);
    void removeCommitted(VkDeviceSize bytes);
    void addDowngraded(VkDeviceSize bytes);

    VkDeviceSize getRequestedBytes() const;
    VkDeviceSize getPeakRequestedBytes() const;
    VkDeviceSize getCommittedBytes() const;
    VkDeviceSize getPeakCommittedBytes() const;
    /**
    Bytes asked for the device that were given in memory of the host, because
    the device had no more (added up, freed or not)
    */
    VkDeviceSize getDowngradedBytes() const;

    /** @return the size in MB (2^20 bytes) with one decimal, "12.5 MB" */
    static java::String toMegabytes(VkDeviceSize bytes);
};

#endif
