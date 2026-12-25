#include "java/util/ArrayList.txx"
#include "render/scene/VulkanObjectBuffers.h"

VulkanBlasInput
VulkanObjectBuffers::toBlasInput(
    VkDevice device, uint32_t nbIndices, uint32_t nbVertices) const
{
    return VulkanBlasInput::fromTriangles(
        VulkanBuffers::getBufferDeviceAddress(device, vertexBuffer.buffer),
        sizeof(AppVertex), nbVertices,
        VulkanBuffers::getBufferDeviceAddress(device, indexBuffer.buffer),
        nbIndices);
}
