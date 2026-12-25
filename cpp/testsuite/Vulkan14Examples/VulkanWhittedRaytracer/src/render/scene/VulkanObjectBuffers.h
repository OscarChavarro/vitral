#ifndef __VULKAN_OBJECT_BUFFERS__
#define __VULKAN_OBJECT_BUFFERS__

#include "model/AppVertex.h"
#include "vsdk/toolkit/render/vulkan14/buffer/VulkanBuffers.h"
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanBlasInput.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"

class VulkanObjectBuffers {
  public:
    VulkanBufferResource vertexBuffer;
    VulkanBufferResource indexBuffer;
    VulkanBufferResource matColorBuffer;
    VulkanBufferResource matIndexBuffer;

    VulkanBlasInput toBlasInput(
        VkDevice device, uint32_t nbIndices, uint32_t nbVertices) const;
};

#endif
