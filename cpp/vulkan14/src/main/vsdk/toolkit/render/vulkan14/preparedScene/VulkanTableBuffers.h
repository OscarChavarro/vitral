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
    void destroy();

    VkDescriptorBufferInfo getDescriptor(uint32_t binding) const;
};

#endif
