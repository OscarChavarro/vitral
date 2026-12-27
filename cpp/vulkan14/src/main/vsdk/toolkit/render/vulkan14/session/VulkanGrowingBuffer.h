#ifndef __VULKAN_GROWING_BUFFER__
#define __VULKAN_GROWING_BUFFER__

#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"

/**
A storage buffer that is made again, larger, when its contents need it. It is
in the device or, mapped, in the host. One that does not fit is a fatal
error, that names it and gives the bytes that it needs.
*/
class VulkanGrowingBuffer final {
  public:
    enum Place {
        DEVICE,
        HOST_FOR_WRITING,
        HOST_FOR_READING
    };

  private:
    /// BORROW: session of the program; outlives this buffer; never deleted here.
    VulkanSession *sessionRef;
    /// BORROW: literal of the program; never deleted here.
    const char *nameRef;
    Place place;
    VulkanBufferResource buffer;
    VkDeviceSize capacity;
    /// ARENA: mapped memory of `buffer`, or null in the device.
    void *memory;

    void release(VulkanBufferResource &released);

  public:
    VulkanGrowingBuffer();
    ~VulkanGrowingBuffer();
    VulkanGrowingBuffer(const VulkanGrowingBuffer &) = delete;
    VulkanGrowingBuffer &operator=(const VulkanGrowingBuffer &) = delete;

    /// BORROW: `inSessionRef`: kept in attribute `sessionRef` (see its owner); never deleted here.
    /// BORROW: `inNameRef`: kept in attribute `nameRef` (see its owner); never deleted here.
    void init(VulkanSession *inSessionRef, Place inPlace, const char *inNameRef);
    /** Before the session is closed, when the device does not use it */
    void destroy();

    /**
    Makes room for the bytes, when the device does not use the buffer.
    @param keptBytes the ones at the beginning that keep their contents; only in
    the device
    */
    void reserve(VkDeviceSize bytes, VkDeviceSize keptBytes);

    VkBuffer getBuffer() const;
    VkDescriptorBufferInfo getDescriptor() const;
    /// ARENA (return): attribute `memory`; valid until the next `reserve`.
    void *getMemory() const;
};

#endif
