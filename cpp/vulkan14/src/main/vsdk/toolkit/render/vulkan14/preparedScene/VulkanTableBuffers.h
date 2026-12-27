#ifndef __VULKAN_TABLE_BUFFERS__
#define __VULKAN_TABLE_BUFFERS__

#include <cstdint>

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"

class VulkanResourceAllocator;

/**
The device copy of the shading data of a scene, whatever its layout is: a
table of numbers in the precision of the shaders, one of integers and one of
32 bit words (texels), as three storage buffers in this order.
*/
class VulkanTableBuffers {
  public:
    static const uint32_t BINDING_COUNT = 3;

  private:
    VulkanResourceAllocator *resourceAllocator;
    VulkanBufferResource buffers[BINDING_COUNT];
    VulkanBufferResource hostNumbers; // Before their copy to a buffer that has others

    template <class T>
    void upload(VkCommandBuffer cmd, uint32_t binding, const java::ArrayList<T> &values);

  public:
    VulkanTableBuffers();

    void init(VulkanResourceAllocator *allocator);
    /**
    Creates the buffers and records their copy.
    @param isDoublePrecision whether the shaders are the DOUBLE_PRECISION
    variant
    */
    void upload(VkCommandBuffer cmd, const java::ArrayList<double> &numbers,
        const java::ArrayList<int32_t> &integers, const java::ArrayList<uint32_t> &words,
        bool isDoublePrecision);
    /**
    Puts after the numbers of the last `upload`, whose commands are in `cmd` too,
    the first `count` ones of a buffer of the device in the same precision. The
    index of the first one is the size of the table that was uploaded
    */
    void appendNumbers(VkCommandBuffer cmd, long int uploaded, VkBuffer source, long int count, bool isDoublePrecision);
    void destroy();

    /** @return the bytes of the device that `upload` takes */
    static VkDeviceSize getRequiredBytes(const java::ArrayList<double> &numbers,
        const java::ArrayList<int32_t> &integers, const java::ArrayList<uint32_t> &words,
        bool isDoublePrecision);
    /**
    The bytes that a buffer of `rows` records takes from the allocator, which
    gives units of 256 bytes. An empty table has one unused row.
    */
    static VkDeviceSize getArrayBytes(long int rows, size_t rowBytes);

    /**
    A number of a mapped table in the precision of the shaders. One that single
    precision does not hold becomes its largest one, because an infinite one
    times zero is not zero
    */
    /// BORROW: `tableRef`: valid during the call; never deleted here.
    static void writeNumber(void *tableRef, long int index, double value, bool isDoublePrecision);
    /// BORROW: `tableRef`: valid during the call; never deleted here.
    static double readNumber(const void *tableRef, long int index, bool isDoublePrecision);

    VkDescriptorBufferInfo getDescriptor(uint32_t binding) const;
};

#endif
